#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <algorithm>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>

#include "BinaryData.h"

namespace
{
constexpr int sf2PresetHeaderRecordSize = 38;

std::vector<LeapPadSoundFontInstrumentAudioProcessor::EmbeddedSoundFontInfo> makeEmbeddedSoundFonts()
{
    return {
        { "LeapPad_Mainstream___Imagination_Desk.sf2", "LeapPad Mainstream Imagination Desk" },
        { "Leap-Font__complete_set_.sf2", "Leap-Font Complete Set" },
        { "Learning_Screen.sf2", "Learning Screen" },
        { "My_First_LeapPad.sf2", "My First LeapPad" }
    };
}

juce::String describeOsStatus(OSStatus status)
{
    return "OSStatus " + juce::String(static_cast<int>(status));
}

AudioStreamBasicDescription makeStreamDescription(double sampleRate, UInt32 channelCount)
{
    AudioStreamBasicDescription stream{};
    stream.mSampleRate = sampleRate;
    stream.mFormatID = kAudioFormatLinearPCM;
    stream.mFormatFlags = kAudioFormatFlagsNativeFloatPacked | kAudioFormatFlagIsNonInterleaved;
    stream.mBytesPerPacket = sizeof(float);
    stream.mFramesPerPacket = 1;
    stream.mBytesPerFrame = sizeof(float);
    stream.mChannelsPerFrame = channelCount;
    stream.mBitsPerChannel = 32;
    return stream;
}

juce::String trimPresetName(const juce::String& text)
{
    return text.trimEnd().trim();
}

juce::String readFixedLengthSf2Name(const char* bytes, size_t length)
{
    size_t actualLength = 0;

    while (actualLength < length && bytes[actualLength] != '\0')
        ++actualLength;

    return trimPresetName(juce::String::fromUTF8(bytes, static_cast<int>(actualLength)));
}

juce::String describeMidiMessageForUi(const juce::MidiMessage& message)
{
    if (message.isNoteOn())
        return "Note On ch " + juce::String(message.getChannel())
            + " note " + juce::String(message.getNoteNumber())
            + " vel " + juce::String(static_cast<int>(message.getVelocity()));

    if (message.isNoteOff())
        return "Note Off ch " + juce::String(message.getChannel())
            + " note " + juce::String(message.getNoteNumber())
            + " release " + juce::String(static_cast<int>(message.getVelocity()));

    if (message.isProgramChange())
        return "Program Change ch " + juce::String(message.getChannel())
            + " program " + juce::String(message.getProgramChangeNumber());

    if (message.isController())
        return "CC ch " + juce::String(message.getChannel())
            + " cc " + juce::String(message.getControllerNumber())
            + " value " + juce::String(message.getControllerValue());

    if (message.isPitchWheel())
        return "Pitch Bend ch " + juce::String(message.getChannel())
            + " value " + juce::String(message.getPitchWheelValue());

    return message.getDescription();
}

juce::String describeMidiMessageForUi(const juce::MidiMessage& message, const juce::uint8* rawData, int rawSize)
{
    auto description = describeMidiMessageForUi(message);

    if (rawData != nullptr && rawSize > 0)
    {
        juce::StringArray bytes;

        for (int i = 0; i < rawSize; ++i)
            bytes.add(juce::String::toHexString(static_cast<int>(rawData[i])).paddedLeft('0', 2).toUpperCase());

        description += " raw[" + bytes.joinIntoString(" ") + "]";
    }

    return description;
}

juce::MidiMessage applyMinimumVelocityClamp(const juce::MidiMessage& message, int minimumVelocity)
{
    if (!message.isNoteOn())
        return message;

    const auto clampedVelocity = juce::jlimit(1, 127, juce::jmax(minimumVelocity, static_cast<int>(message.getVelocity())));

    if (clampedVelocity == static_cast<int>(message.getVelocity()))
        return message;

    return juce::MidiMessage::noteOn(message.getChannel(),
                                     message.getNoteNumber(),
                                     static_cast<juce::uint8>(clampedVelocity));
}

juce::String makeLogTimestamp()
{
    return juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M:%S.%3Q");
}

const char* findBinaryResourceNameForOriginalFile(const juce::String& originalFileName)
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (originalFileName == BinaryData::originalFilenames[i])
            return BinaryData::namedResourceList[i];
    }

    return nullptr;
}
} // namespace

LeapPadSoundFontInstrumentAudioProcessor::LeapPadSoundFontInstrumentAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      embeddedSoundFonts(makeEmbeddedSoundFonts())
{
    ensureLogFile();
    appendLog("Processor created.");
    warmEmbeddedSoundFontCaches();
}

LeapPadSoundFontInstrumentAudioProcessor::~LeapPadSoundFontInstrumentAudioProcessor()
{
    appendLog("Processor destroyed.");
    destroySampler();
}

const juce::String LeapPadSoundFontInstrumentAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool LeapPadSoundFontInstrumentAudioProcessor::acceptsMidi() const
{
    return true;
}

bool LeapPadSoundFontInstrumentAudioProcessor::producesMidi() const
{
    return false;
}

bool LeapPadSoundFontInstrumentAudioProcessor::isMidiEffect() const
{
    return false;
}

double LeapPadSoundFontInstrumentAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int LeapPadSoundFontInstrumentAudioProcessor::getNumPrograms()
{
    return juce::jmax(1, static_cast<int>(presets.size()));
}

int LeapPadSoundFontInstrumentAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void LeapPadSoundFontInstrumentAudioProcessor::setCurrentProgram(int index)
{
    const auto newProgram = juce::jlimit(0, getNumPrograms() - 1, index);

    if (newProgram == currentProgram)
        return;

    currentProgram = newProgram;

    if (samplerUnit != nullptr)
    {
        if (loadCurrentSoundFont())
        {
            resetVoices();
            renderedSamples = 0;
        }
    }
}

const juce::String LeapPadSoundFontInstrumentAudioProcessor::getProgramName(int index)
{
    if (juce::isPositiveAndBelow(index, static_cast<int>(presets.size())))
        return presets[static_cast<size_t>(index)].name;

    return "Preset " + juce::String(index);
}

void LeapPadSoundFontInstrumentAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void LeapPadSoundFontInstrumentAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    renderedSamples = 0;
    appendLog("prepareToPlay sampleRate=" + juce::String(sampleRate) + " blockSize=" + juce::String(samplesPerBlock));

    createSampler(sampleRate, samplesPerBlock);
}

void LeapPadSoundFontInstrumentAudioProcessor::releaseResources()
{
    appendLog("releaseResources");
    destroySampler();
}

bool LeapPadSoundFontInstrumentAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.inputBuses.isEmpty();
}

void LeapPadSoundFontInstrumentAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (samplerUnit == nullptr)
        return;

    int cursor = 0;
    juce::StringArray hostEventsThisBlock;

    for (const auto metadata : midiMessages)
    {
        const auto eventSample = juce::jlimit(0, buffer.getNumSamples(), static_cast<int>(metadata.samplePosition));

        processScheduledNoteOffs(buffer, cursor, eventSample);

        if (eventSample > cursor)
            renderSampler(buffer, cursor, eventSample - cursor);

        const auto originalMessage = metadata.getMessage();
        const auto message = applyMinimumVelocityClamp(originalMessage, minimumIncomingVelocity);
        hostEventsThisBlock.add(describeMidiMessageForUi(message, message.getRawData(), message.getRawDataSize()));
        sendMidiMessage(message);

        if (message.isNoteOn())
            scheduleLimitedNoteOff(message, renderedSamples + eventSample);
        else if (message.isNoteOff())
            clearLimitedNote(message);

        cursor = eventSample;
    }

    processScheduledNoteOffs(buffer, cursor, buffer.getNumSamples());

    if (cursor < buffer.getNumSamples())
        renderSampler(buffer, cursor, buffer.getNumSamples() - cursor);

    if (!hostEventsThisBlock.isEmpty())
    {
        lastHostMidiText = hostEventsThisBlock.joinIntoString(" | ");
        appendLog("Host MIDI block: " + lastHostMidiText);
    }

    midiMessages.clear();
}

void LeapPadSoundFontInstrumentAudioProcessor::scheduleLimitedNoteOff(const juce::MidiMessage& message, juce::int64 noteOnSampleTime)
{
    clearLimitedNote(message);

    if (!message.isNoteOn() || maximumNoteLengthMs <= 0 || currentSampleRate <= 0.0)
        return;

    const auto noteLengthSamples = static_cast<juce::int64>(((static_cast<double>(maximumNoteLengthMs) / 1000.0) * currentSampleRate) + 0.5);

    if (noteLengthSamples <= 0)
        return;

    limitedNotes.push_back({ message.getChannel(), message.getNoteNumber(), noteOnSampleTime + noteLengthSamples });
}

void LeapPadSoundFontInstrumentAudioProcessor::clearLimitedNote(const juce::MidiMessage& message)
{
    if (!message.isNoteOnOrOff())
        return;

    limitedNotes.erase(std::remove_if(limitedNotes.begin(), limitedNotes.end(), [&message](const LimitedNoteInfo& info)
    {
        return info.midiChannel == message.getChannel() && info.noteNumber == message.getNoteNumber();
    }), limitedNotes.end());
}

void LeapPadSoundFontInstrumentAudioProcessor::processScheduledNoteOffs(juce::AudioBuffer<float>& buffer, int& cursor, int blockNumSamples)
{
    if (limitedNotes.empty())
        return;

    for (;;)
    {
        auto nextIt = std::min_element(limitedNotes.begin(), limitedNotes.end(), [](const LimitedNoteInfo& a, const LimitedNoteInfo& b)
        {
            return a.offSample < b.offSample;
        });

        if (nextIt == limitedNotes.end())
            return;

        const auto relativeSample = static_cast<int>(nextIt->offSample - renderedSamples);

        if (relativeSample < cursor)
        {
            const auto forcedMessage = juce::MidiMessage::noteOff(nextIt->midiChannel, nextIt->noteNumber);
            sendMidiMessage(forcedMessage);
            appendLog("Forced note off ch " + juce::String(nextIt->midiChannel)
                      + " note " + juce::String(nextIt->noteNumber)
                      + " at sample " + juce::String(nextIt->offSample));
            limitedNotes.erase(nextIt);
            continue;
        }

        if (relativeSample > blockNumSamples)
            return;

        if (relativeSample > cursor)
            renderSampler(buffer, cursor, relativeSample - cursor);

        const auto forcedMessage = juce::MidiMessage::noteOff(nextIt->midiChannel, nextIt->noteNumber);
        sendMidiMessage(forcedMessage);
        appendLog("Forced note off ch " + juce::String(nextIt->midiChannel)
                  + " note " + juce::String(nextIt->noteNumber)
                  + " at sample " + juce::String(nextIt->offSample));
        cursor = relativeSample;
        limitedNotes.erase(nextIt);
    }
}

bool LeapPadSoundFontInstrumentAudioProcessor::createSampler(double sampleRate, int maximumBlockSize)
{
    destroySampler();

    AudioComponentDescription description{};
    description.componentType = kAudioUnitType_MusicDevice;
    description.componentSubType = kAudioUnitSubType_Sampler;
    description.componentManufacturer = kAudioUnitManufacturer_Apple;

    const auto component = AudioComponentFindNext(nullptr, &description);

    if (component == nullptr)
    {
        setStatus("Apple AUSampler component was not found.");
        appendLog("createSampler failed: component not found");
        return false;
    }

    auto status = AudioComponentInstanceNew(component, &samplerUnit);

    if (status != noErr || samplerUnit == nullptr)
    {
        samplerUnit = nullptr;
        setStatus("Could not create Apple AUSampler (" + describeOsStatus(status) + ").");
        appendLog("createSampler failed: AudioComponentInstanceNew " + describeOsStatus(status));
        return false;
    }

    const auto format = makeStreamDescription(sampleRate, 2);
    status = AudioUnitSetProperty(samplerUnit,
                                  kAudioUnitProperty_StreamFormat,
                                  kAudioUnitScope_Output,
                                  0,
                                  &format,
                                  sizeof(format));

    if (status != noErr)
    {
        setStatus("Could not set sampler stream format (" + describeOsStatus(status) + ").");
        appendLog("createSampler failed: stream format " + describeOsStatus(status));
        destroySampler();
        return false;
    }

    const UInt32 maxFramesPerSlice = static_cast<UInt32>(juce::jmax(32, maximumBlockSize));
    status = AudioUnitSetProperty(samplerUnit,
                                  kAudioUnitProperty_MaximumFramesPerSlice,
                                  kAudioUnitScope_Global,
                                  0,
                                  &maxFramesPerSlice,
                                  sizeof(maxFramesPerSlice));

    if (status != noErr)
    {
        setStatus("Could not set maximum frames per slice (" + describeOsStatus(status) + ").");
        appendLog("createSampler failed: max frames " + describeOsStatus(status));
        destroySampler();
        return false;
    }

    status = AudioUnitInitialize(samplerUnit);

    if (status != noErr)
    {
        setStatus("Could not initialise Apple AUSampler (" + describeOsStatus(status) + ").");
        appendLog("createSampler failed: AudioUnitInitialize " + describeOsStatus(status));
        destroySampler();
        return false;
    }

    if (!loadCurrentSoundFont())
    {
        appendLog("createSampler failed: loadCurrentSoundFont");
        destroySampler();
        return false;
    }

    resetVoices();
    appendLog("createSampler succeeded");
    return true;
}

void LeapPadSoundFontInstrumentAudioProcessor::destroySampler()
{
    if (samplerUnit == nullptr)
        return;

    appendLog("destroySampler");
    AudioUnitUninitialize(samplerUnit);
    AudioComponentInstanceDispose(samplerUnit);
    samplerUnit = nullptr;
    limitedNotes.clear();
}

bool LeapPadSoundFontInstrumentAudioProcessor::ensureEmbeddedSoundFontOnDisk(int embeddedIndex, juce::File& outFile)
{
    const auto supportDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                      .getChildFile("LeapPadSoundFontInstrument");

    if (!supportDirectory.exists() && !supportDirectory.createDirectory())
    {
        setStatus("Could not create support directory: " + supportDirectory.getFullPathName());
        appendLog("ensureSoundFontOnDisk failed: cannot create support directory " + supportDirectory.getFullPathName());
        return false;
    }

    if (!juce::isPositiveAndBelow(embeddedIndex, static_cast<int>(embeddedSoundFonts.size())))
        return false;

    const auto& embeddedInfo = embeddedSoundFonts[static_cast<size_t>(embeddedIndex)];
    extractedSoundFontFile = supportDirectory.getChildFile(embeddedInfo.fileName);
    outFile = extractedSoundFontFile;

    const auto* resourceName = findBinaryResourceNameForOriginalFile(embeddedInfo.fileName);

    if (resourceName == nullptr)
    {
        appendLog("ensureEmbeddedSoundFontOnDisk failed: no BinaryData resource name for " + embeddedInfo.fileName);
        return false;
    }

    int resourceSize = 0;
    const auto* resourceData = BinaryData::getNamedResource(resourceName, resourceSize);

    if (resourceData == nullptr || resourceSize <= 0)
    {
        appendLog("ensureEmbeddedSoundFontOnDisk failed: missing BinaryData payload for " + embeddedInfo.fileName);
        return false;
    }

    if (extractedSoundFontFile.existsAsFile() && extractedSoundFontFile.getSize() == resourceSize)
        return true;

    juce::FileOutputStream output(extractedSoundFontFile);

    if (!output.openedOk())
    {
        setStatus("Could not write embedded SoundFont to disk.");
        appendLog("ensureSoundFontOnDisk failed: cannot open " + extractedSoundFontFile.getFullPathName());
        return false;
    }

    if (!output.write(resourceData, static_cast<size_t>(resourceSize)))
    {
        setStatus("Failed while writing the embedded SoundFont.");
        appendLog("ensureSoundFontOnDisk failed: write error");
        return false;
    }

    output.flush();
    appendLog("Embedded SoundFont written to " + extractedSoundFontFile.getFullPathName());
    return true;
}

bool LeapPadSoundFontInstrumentAudioProcessor::ensureLogFile()
{
    const auto supportDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                      .getChildFile("LeapPadSoundFontInstrument");

    if (!supportDirectory.exists() && !supportDirectory.createDirectory())
        return false;

    logFile = supportDirectory.getChildFile("debug.log");

    if (!logFile.existsAsFile())
        logFile.replaceWithText({});

    return logFile.existsAsFile();
}

void LeapPadSoundFontInstrumentAudioProcessor::appendLog(const juce::String& message)
{
    if (!ensureLogFile())
        return;

    juce::FileOutputStream output(logFile);

    if (!output.openedOk())
        return;

    output.setPosition(output.getFile().getSize());
    output.writeText(makeLogTimestamp() + " " + message + "\n", false, false, "\n");
    output.flush();
}

bool LeapPadSoundFontInstrumentAudioProcessor::refreshPresetListFromFile(const juce::File& file)
{
    const auto fileSize = file.existsAsFile() ? file.getSize() : -1;

    if (file == presetListSourceFile && fileSize == presetListSourceSize && !presets.empty())
        return true;

    std::vector<PresetInfo> parsedPresets;

    if (!parsePresetListFromFile(file, parsedPresets))
        return false;

    presets = std::move(parsedPresets);

    presetListSourceFile = file;
    presetListSourceSize = fileSize;
    currentProgram = juce::jlimit(0, static_cast<int>(presets.size()) - 1, currentProgram);
    appendLog("Parsed " + juce::String(static_cast<int>(presets.size())) + " presets from " + file.getFileName());
    return true;
}

bool LeapPadSoundFontInstrumentAudioProcessor::parsePresetListFromFile(const juce::File& file, std::vector<PresetInfo>& destination)
{
    destination.clear();

    juce::FileInputStream input(file);

    if (!input.openedOk())
        return false;

    juce::MemoryBlock data;
    input.readIntoMemoryBlock(data);

    const auto* bytes = static_cast<const char*>(data.getData());
    const auto totalSize = static_cast<size_t>(data.getSize());

    for (size_t i = 0; i + 8 < totalSize; ++i)
    {
        if (std::memcmp(bytes + i, "phdr", 4) != 0)
            continue;

        const auto chunkSize = juce::ByteOrder::littleEndianInt(bytes + i + 4);
        const auto recordsStart = i + 8;
        const auto recordsSize = static_cast<size_t>(chunkSize);

        if (recordsStart + recordsSize > totalSize)
            break;

        for (size_t offset = 0; offset + sf2PresetHeaderRecordSize <= recordsSize; offset += sf2PresetHeaderRecordSize)
        {
            const auto* record = bytes + recordsStart + offset;
            const auto name = readFixedLengthSf2Name(record, 20);

            if (name == "EOP")
                break;

            PresetInfo preset;
            preset.name = name.isNotEmpty() ? name : ("Preset " + juce::String(static_cast<int>(destination.size())));
            preset.preset = juce::ByteOrder::littleEndianShort(record + 20);
            preset.bank = juce::ByteOrder::littleEndianShort(record + 22);
            destination.push_back(std::move(preset));
        }

        break;
    }

    if (destination.empty())
        destination.push_back({ "Preset 0", 0, 0 });

    return true;
}

void LeapPadSoundFontInstrumentAudioProcessor::warmEmbeddedSoundFontCaches()
{
    embeddedPresetCache.clear();
    embeddedPresetCache.resize(embeddedSoundFonts.size());

    for (int i = 0; i < static_cast<int>(embeddedSoundFonts.size()); ++i)
    {
        juce::File embeddedFile;

        if (!ensureEmbeddedSoundFontOnDisk(i, embeddedFile))
            continue;

        parsePresetListFromFile(embeddedFile, embeddedPresetCache[static_cast<size_t>(i)]);
        appendLog("Cached " + juce::String(static_cast<int>(embeddedPresetCache[static_cast<size_t>(i)].size()))
                  + " presets for embedded SF2 " + embeddedSoundFonts[static_cast<size_t>(i)].displayName);
    }

    if (juce::isPositiveAndBelow(currentEmbeddedSoundFontIndex, static_cast<int>(embeddedPresetCache.size()))
        && !embeddedPresetCache[static_cast<size_t>(currentEmbeddedSoundFontIndex)].empty())
    {
        presets = embeddedPresetCache[static_cast<size_t>(currentEmbeddedSoundFontIndex)];
        currentProgram = juce::jlimit(0, static_cast<int>(presets.size()) - 1, currentProgram);
    }
}

bool LeapPadSoundFontInstrumentAudioProcessor::loadCurrentSoundFont()
{
    juce::File sourceFile;
    juce::String sourceLabel;

    if (useExternalSoundFontFile && selectedSoundFontFile.existsAsFile())
    {
        sourceFile = selectedSoundFontFile;
        sourceLabel = "External " + selectedSoundFontFile.getFileName();
    }
    else
    {
        if (!ensureEmbeddedSoundFontOnDisk(currentEmbeddedSoundFontIndex, sourceFile))
            return false;

        sourceLabel = "Embedded " + embeddedSoundFonts[static_cast<size_t>(currentEmbeddedSoundFontIndex)].displayName;
    }

    if (!refreshPresetListFromFile(sourceFile))
        return false;

    if (sourceFile == loadedSoundFontFile && currentProgram == loadedPresetIndex)
        return true;

    return loadSoundFontFile(sourceFile, sourceLabel);
}

bool LeapPadSoundFontInstrumentAudioProcessor::loadSoundFontFile(const juce::File& file, const juce::String& sourceLabel)
{
    const auto fullPath = file.getFullPathName().toRawUTF8();
    auto url = CFURLCreateFromFileSystemRepresentation(kCFAllocatorDefault,
                                                       reinterpret_cast<const UInt8*>(fullPath),
                                                       static_cast<CFIndex>(std::strlen(fullPath)),
                                                       false);

    if (url == nullptr)
    {
        setStatus("Could not create a file URL for " + file.getFileName() + ".");
        appendLog("loadSoundFontFile failed: CFURLCreateFromFileSystemRepresentation for " + file.getFullPathName());
        return false;
    }

    const auto selectedIndex = juce::jlimit(0, static_cast<int>(presets.size()) - 1, currentProgram);
    const auto& selectedPreset = presets[static_cast<size_t>(selectedIndex)];

    auto bankCandidatesForSf2Bank = [](int bankNumber)
    {
        std::vector<std::pair<UInt8, UInt8>> candidates;
        const auto addCandidate = [&candidates](UInt8 msb, UInt8 lsb)
        {
            const auto candidate = std::pair<UInt8, UInt8>(msb, lsb);

            if (std::find(candidates.begin(), candidates.end(), candidate) == candidates.end())
                candidates.push_back(candidate);
        };

        const auto bankLsb = static_cast<UInt8>(bankNumber & 0x7f);
        const auto splitMsb = static_cast<UInt8>((bankNumber >> 7) & 0x7f);

        if (bankNumber == 0)
        {
            addCandidate(kAUSampler_DefaultMelodicBankMSB, kAUSampler_DefaultBankLSB);
            addCandidate(0, 0);
            return candidates;
        }

        if (bankNumber == 128)
        {
            addCandidate(kAUSampler_DefaultPercussionBankMSB, kAUSampler_DefaultBankLSB);
            addCandidate(1, 0);
            return candidates;
        }

        // Some SF2 files store nonzero melodic banks as a bank LSB under the default melodic MSB.
        if (bankNumber > 0 && bankNumber < 128)
            addCandidate(kAUSampler_DefaultMelodicBankMSB, bankLsb);

        addCandidate(splitMsb, bankLsb);
        addCandidate(0, bankLsb);
        addCandidate(kAUSampler_DefaultMelodicBankMSB, kAUSampler_DefaultBankLSB);
        return candidates;
    };

    auto tryLoadPreset = [this, url](UInt8 bankMSB, UInt8 bankLSB, UInt8 presetID)
    {
        AUSamplerInstrumentData instrumentData {};
        instrumentData.fileURL = url;
        instrumentData.instrumentType = kInstrumentType_SF2Preset;
        instrumentData.bankMSB = bankMSB;
        instrumentData.bankLSB = bankLSB;
        instrumentData.presetID = presetID;

        return AudioUnitSetProperty(samplerUnit,
                                    kAUSamplerProperty_LoadInstrument,
                                    kAudioUnitScope_Global,
                                    0,
                                    &instrumentData,
                                    sizeof(instrumentData));
    };

    const auto bankCandidates = bankCandidatesForSf2Bank(selectedPreset.bank);
    OSStatus status = noErr;
    bool loaded = false;

    for (const auto& [bankMSB, bankLSB] : bankCandidates)
    {
        appendLog("Loading preset name=\"" + selectedPreset.name
                  + "\" bank=" + juce::String(selectedPreset.bank)
                  + " preset=" + juce::String(selectedPreset.preset)
                  + " msb=" + juce::String(static_cast<int>(bankMSB))
                  + " lsb=" + juce::String(static_cast<int>(bankLSB))
                  + " source=" + file.getFullPathName());

        status = tryLoadPreset(bankMSB, bankLSB, static_cast<UInt8>(selectedPreset.preset & 0x7f));

        if (status == noErr)
        {
            loaded = true;
            break;
        }

        appendLog("Load attempt failed: " + describeOsStatus(status));
    }

    CFRelease(url);

    if (!loaded)
    {
        setStatus("Apple AUSampler could not load " + selectedPreset.name + " from " + file.getFileName() + " (" + describeOsStatus(status) + ").");
        appendLog("loadSoundFontFile failed: " + describeOsStatus(status));
        return false;
    }

    currentSoundFontLabel = sourceLabel;
    loadedSoundFontFile = file;
    loadedPresetIndex = selectedIndex;
    setStatus("Loaded " + selectedPreset.name + " from " + sourceLabel + ".");
    appendLog("loadSoundFontFile succeeded");
    return true;
}

void LeapPadSoundFontInstrumentAudioProcessor::renderSampler(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (samplerUnit == nullptr || numSamples <= 0)
        return;

    struct StereoAudioBufferList
    {
        AudioBufferList list;
        AudioBuffer extraBuffer;
    };

    StereoAudioBufferList audioData{};
    audioData.list.mNumberBuffers = static_cast<UInt32>(buffer.getNumChannels());

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto& audioBuffer = audioData.list.mBuffers[channel];
        audioBuffer.mNumberChannels = 1;
        audioBuffer.mDataByteSize = static_cast<UInt32>(numSamples * sizeof(float));
        audioBuffer.mData = buffer.getWritePointer(channel, startSample);
    }

    AudioTimeStamp timeStamp{};
    timeStamp.mFlags = kAudioTimeStampSampleTimeValid;
    timeStamp.mSampleTime = static_cast<Float64>(renderedSamples);

    AudioUnitRenderActionFlags flags = 0;
    const auto status = AudioUnitRender(samplerUnit, &flags, &timeStamp, 0, static_cast<UInt32>(numSamples), &audioData.list);

    if (status != noErr)
    {
        buffer.clear(startSample, numSamples);
        setStatus("Audio render failed (" + describeOsStatus(status) + ").");
        appendLog("AudioUnitRender failed: " + describeOsStatus(status));
    }

    renderedSamples += numSamples;
}

void LeapPadSoundFontInstrumentAudioProcessor::sendMidiMessage(const juce::MidiMessage& message)
{
    if (samplerUnit == nullptr)
        return;

    const auto* raw = message.getRawData();
    const auto rawSize = message.getRawDataSize();
    appendLog("Forward MIDI: " + describeMidiMessageForUi(message, raw, rawSize));

    if (message.isNoteOn())
    {
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(raw[0]),
                             static_cast<UInt32>(rawSize > 1 ? raw[1] : message.getNoteNumber()),
                             static_cast<UInt32>(rawSize > 2 ? raw[2] : message.getVelocity()),
                             0);
    }
    else if (message.isNoteOff())
    {
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(raw[0]),
                             static_cast<UInt32>(rawSize > 1 ? raw[1] : message.getNoteNumber()),
                             static_cast<UInt32>(rawSize > 2 ? raw[2] : 0),
                             0);
    }
    else if (message.isProgramChange())
    {
        MusicDeviceMIDIEvent(samplerUnit, static_cast<UInt32>(message.getRawData()[0]), static_cast<UInt32>(message.getProgramChangeNumber()), 0, 0);
    }
    else if (message.isPitchWheel())
    {
        const auto value = message.getPitchWheelValue();
        const auto lsb = static_cast<UInt32>(value & 0x7f);
        const auto msb = static_cast<UInt32>((value >> 7) & 0x7f);
        MusicDeviceMIDIEvent(samplerUnit, static_cast<UInt32>(message.getRawData()[0]), lsb, msb, 0);
    }
    else if (message.isController())
    {
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(message.getRawData()[0]),
                             static_cast<UInt32>(message.getControllerNumber()),
                             static_cast<UInt32>(message.getControllerValue()),
                             0);
    }
    else if (message.isAftertouch())
    {
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(message.getRawData()[0]),
                             static_cast<UInt32>(message.getNoteNumber()),
                             static_cast<UInt32>(message.getAfterTouchValue()),
                             0);
    }
    else if (message.isChannelPressure())
    {
        MusicDeviceMIDIEvent(samplerUnit, static_cast<UInt32>(message.getRawData()[0]), static_cast<UInt32>(message.getChannelPressureValue()), 0, 0);
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        MusicDeviceMIDIEvent(samplerUnit, static_cast<UInt32>(message.getRawData()[0]), static_cast<UInt32>(message.getControllerNumber()), 0, 0);
    }
}

void LeapPadSoundFontInstrumentAudioProcessor::resetVoices()
{
    if (samplerUnit == nullptr)
        return;

    for (int channel = 1; channel <= 16; ++channel)
    {
        MusicDeviceMIDIEvent(samplerUnit, juce::MidiMessage::allNotesOff(channel).getRawData()[0], 123, 0, 0);
        MusicDeviceMIDIEvent(samplerUnit, juce::MidiMessage::allSoundOff(channel).getRawData()[0], 120, 0, 0);
        MusicDeviceMIDIEvent(samplerUnit, juce::MidiMessage::controllerEvent(channel, 7, 100).getRawData()[0], 7, 100, 0);
    }
}

void LeapPadSoundFontInstrumentAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("LeapPadSoundFontInstrumentState");
    state.setProperty("program", currentProgram, nullptr);
    state.setProperty("currentEmbeddedSoundFontIndex", currentEmbeddedSoundFontIndex, nullptr);
    state.setProperty("useExternalSoundFontFile", useExternalSoundFontFile, nullptr);
    state.setProperty("selectedSoundFontPath", selectedSoundFontFile.getFullPathName(), nullptr);
    state.setProperty("minimumIncomingVelocity", minimumIncomingVelocity, nullptr);
    state.setProperty("maximumNoteLengthMs", maximumNoteLengthMs, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void LeapPadSoundFontInstrumentAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const auto xmlState = getXmlFromBinary(data, sizeInBytes);

    if (xmlState == nullptr)
        return;

    const juce::ValueTree state = juce::ValueTree::fromXml(*xmlState);

    if (!state.isValid())
        return;

    currentProgram = static_cast<int>(state.getProperty("program", 0));
    currentEmbeddedSoundFontIndex = juce::jlimit(0,
                                                 juce::jmax(0, static_cast<int>(embeddedSoundFonts.size()) - 1),
                                                 static_cast<int>(state.getProperty("currentEmbeddedSoundFontIndex", 0)));
    useExternalSoundFontFile = static_cast<bool>(state.getProperty("useExternalSoundFontFile", false));
    selectedSoundFontFile = juce::File(state.getProperty("selectedSoundFontPath").toString());
    minimumIncomingVelocity = juce::jlimit(1, 127, static_cast<int>(state.getProperty("minimumIncomingVelocity", 1)));
    maximumNoteLengthMs = juce::jlimit(0, 5000, static_cast<int>(state.getProperty("maximumNoteLengthMs", 0)));

    if (!useExternalSoundFontFile)
    {
        selectedSoundFontFile = juce::File{};
        warmEmbeddedSoundFontCaches();
    }
    else if (selectedSoundFontFile.existsAsFile())
    {
        refreshPresetListFromFile(selectedSoundFontFile);
    }

    if (samplerUnit != nullptr)
    {
        if (!loadCurrentSoundFont())
            useEmbeddedSoundFont();
    }
}

juce::AudioProcessorEditor* LeapPadSoundFontInstrumentAudioProcessor::createEditor()
{
    return new LeapPadSoundFontInstrumentAudioProcessorEditor(*this);
}

bool LeapPadSoundFontInstrumentAudioProcessor::hasEditor() const
{
    return true;
}

juce::String LeapPadSoundFontInstrumentAudioProcessor::getStatusText() const
{
    return statusText
        + "\nHost MIDI: " + lastHostMidiText
        + "\nPreview: " + lastPreviewMidiText
        + "\nLog: " + logFile.getFullPathName();
}

juce::String LeapPadSoundFontInstrumentAudioProcessor::getCurrentSoundFontLabel() const
{
    return currentSoundFontLabel;
}

juce::StringArray LeapPadSoundFontInstrumentAudioProcessor::getEmbeddedSoundFontNames() const
{
    juce::StringArray names;

    for (size_t i = 0; i < embeddedSoundFonts.size(); ++i)
    {
        const auto presetCount = i < embeddedPresetCache.size() ? static_cast<int>(embeddedPresetCache[i].size()) : 0;
        names.add(embeddedSoundFonts[i].displayName + " (" + juce::String(presetCount) + " presets)");
    }

    return names;
}

int LeapPadSoundFontInstrumentAudioProcessor::getCurrentEmbeddedSoundFontIndex() const
{
    return currentEmbeddedSoundFontIndex;
}

void LeapPadSoundFontInstrumentAudioProcessor::setCurrentEmbeddedSoundFontIndex(int newIndex)
{
    const auto clampedIndex = juce::jlimit(0, static_cast<int>(embeddedSoundFonts.size()) - 1, newIndex);

    if (clampedIndex == currentEmbeddedSoundFontIndex)
        return;

    currentEmbeddedSoundFontIndex = clampedIndex;
    useExternalSoundFontFile = false;
    selectedSoundFontFile = juce::File{};
    presetListSourceFile = juce::File{};
    presetListSourceSize = -1;
    loadedSoundFontFile = juce::File{};
    loadedPresetIndex = -1;
    currentProgram = 0;
    appendLog("Set embedded soundfont index=" + juce::String(currentEmbeddedSoundFontIndex));

    if (juce::isPositiveAndBelow(currentEmbeddedSoundFontIndex, static_cast<int>(embeddedPresetCache.size()))
        && !embeddedPresetCache[static_cast<size_t>(currentEmbeddedSoundFontIndex)].empty())
    {
        presets = embeddedPresetCache[static_cast<size_t>(currentEmbeddedSoundFontIndex)];
    }
    else if (juce::File embeddedFile; ensureEmbeddedSoundFontOnDisk(currentEmbeddedSoundFontIndex, embeddedFile))
    {
        refreshPresetListFromFile(embeddedFile);
    }

    if (samplerUnit != nullptr && loadCurrentSoundFont())
    {
        resetVoices();
        renderedSamples = 0;
    }
}

juce::StringArray LeapPadSoundFontInstrumentAudioProcessor::getProgramNames() const
{
    juce::StringArray names;

    for (const auto& preset : presets)
        names.add(preset.name + " (bank " + juce::String(preset.bank) + ", program " + juce::String(preset.preset) + ")");

    if (names.isEmpty())
        names.add("Preset 0");

    return names;
}

int LeapPadSoundFontInstrumentAudioProcessor::getMinimumIncomingVelocity() const
{
    return minimumIncomingVelocity;
}

void LeapPadSoundFontInstrumentAudioProcessor::setMinimumIncomingVelocity(int newMinimumVelocity)
{
    minimumIncomingVelocity = juce::jlimit(1, 127, newMinimumVelocity);
    appendLog("Set minimumIncomingVelocity=" + juce::String(minimumIncomingVelocity));
}

int LeapPadSoundFontInstrumentAudioProcessor::getMaximumNoteLengthMs() const
{
    return maximumNoteLengthMs;
}

void LeapPadSoundFontInstrumentAudioProcessor::setMaximumNoteLengthMs(int newMaximumNoteLengthMs)
{
    maximumNoteLengthMs = juce::jlimit(0, 5000, newMaximumNoteLengthMs);
    limitedNotes.clear();
    appendLog("Set maximumNoteLengthMs=" + juce::String(maximumNoteLengthMs));
}

bool LeapPadSoundFontInstrumentAudioProcessor::loadExternalSoundFont(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        setStatus("Selected SoundFont does not exist.");
        return false;
    }

    useExternalSoundFontFile = true;
    selectedSoundFontFile = file;
    presetListSourceFile = juce::File{};
    presetListSourceSize = -1;
    loadedSoundFontFile = juce::File{};
    loadedPresetIndex = -1;
    currentProgram = 0;
    appendLog("loadExternalSoundFont " + file.getFullPathName());

    if (samplerUnit == nullptr)
        return refreshPresetListFromFile(selectedSoundFontFile);

    if (loadCurrentSoundFont())
    {
        resetVoices();
        renderedSamples = 0;
        return true;
    }

    useExternalSoundFontFile = false;
    selectedSoundFontFile = juce::File{};
    loadCurrentSoundFont();
    return false;
}

bool LeapPadSoundFontInstrumentAudioProcessor::useEmbeddedSoundFont()
{
    useExternalSoundFontFile = false;
    selectedSoundFontFile = juce::File{};
    appendLog("useEmbeddedSoundFont");

    if (samplerUnit == nullptr)
        return true;

    const auto loaded = loadCurrentSoundFont();

    if (loaded)
    {
        resetVoices();
        renderedSamples = 0;
    }

    return loaded;
}

void LeapPadSoundFontInstrumentAudioProcessor::previewNoteOn(int midiChannel, int noteNumber, int velocity)
{
    lastPreviewMidiText = "Note On ch " + juce::String(midiChannel)
        + " note " + juce::String(noteNumber)
        + " vel " + juce::String(velocity);
    appendLog("Preview MIDI: " + lastPreviewMidiText);

    const auto message = juce::MidiMessage::noteOn(midiChannel, noteNumber, static_cast<juce::uint8>(velocity));
    scheduleLimitedNoteOff(message, renderedSamples);

    if (samplerUnit != nullptr)
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(0x90 | ((midiChannel - 1) & 0x0f)),
                             static_cast<UInt32>(noteNumber),
                             static_cast<UInt32>(velocity),
                             0);
}

void LeapPadSoundFontInstrumentAudioProcessor::previewNoteOff(int midiChannel, int noteNumber)
{
    lastPreviewMidiText = "Note Off ch " + juce::String(midiChannel)
        + " note " + juce::String(noteNumber);
    appendLog("Preview MIDI: " + lastPreviewMidiText);

    clearLimitedNote(juce::MidiMessage::noteOff(midiChannel, noteNumber));

    if (samplerUnit != nullptr)
        MusicDeviceMIDIEvent(samplerUnit,
                             static_cast<UInt32>(0x80 | ((midiChannel - 1) & 0x0f)),
                             static_cast<UInt32>(noteNumber),
                             0,
                             0);
}

void LeapPadSoundFontInstrumentAudioProcessor::setStatus(juce::String newStatus)
{
    statusText = std::move(newStatus);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LeapPadSoundFontInstrumentAudioProcessor();
}
