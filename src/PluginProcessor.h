#pragma once

#include <AudioToolbox/AudioToolbox.h>
#include <juce_audio_processors/juce_audio_processors.h>

class LeapPadSoundFontInstrumentAudioProcessor final : public juce::AudioProcessor
{
public:
    struct EmbeddedSoundFontInfo
    {
        juce::String fileName;
        juce::String displayName;
    };

    struct PresetInfo
    {
        juce::String name;
        int preset = 0;
        int bank = 0;
    };

    struct LimitedNoteInfo
    {
        int midiChannel = 1;
        int noteNumber = 60;
        juce::int64 offSample = 0;
    };

    LeapPadSoundFontInstrumentAudioProcessor();
    ~LeapPadSoundFontInstrumentAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::String getStatusText() const;
    juce::String getCurrentSoundFontLabel() const;
    juce::StringArray getEmbeddedSoundFontNames() const;
    int getCurrentEmbeddedSoundFontIndex() const;
    void setCurrentEmbeddedSoundFontIndex(int newIndex);
    juce::StringArray getProgramNames() const;
    int getMinimumIncomingVelocity() const;
    void setMinimumIncomingVelocity(int newMinimumVelocity);
    int getMaximumNoteLengthMs() const;
    void setMaximumNoteLengthMs(int newMaximumNoteLengthMs);
    bool loadExternalSoundFont(const juce::File& file);
    bool useEmbeddedSoundFont();
    void previewNoteOn(int midiChannel, int noteNumber, int velocity);
    void previewNoteOff(int midiChannel, int noteNumber);

private:
    bool createSampler(double sampleRate, int maximumBlockSize);
    void destroySampler();
    bool ensureEmbeddedSoundFontOnDisk(int embeddedIndex, juce::File& outFile);
    bool parsePresetListFromFile(const juce::File& file, std::vector<PresetInfo>& destination);
    bool refreshPresetListFromFile(const juce::File& file);
    void warmEmbeddedSoundFontCaches();
    bool loadCurrentSoundFont();
    bool loadSoundFontFile(const juce::File& file, const juce::String& sourceLabel);
    bool ensureLogFile();
    void appendLog(const juce::String& message);
    void renderSampler(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void sendMidiMessage(const juce::MidiMessage& message);
    void scheduleLimitedNoteOff(const juce::MidiMessage& message, juce::int64 noteOnSampleTime);
    void clearLimitedNote(const juce::MidiMessage& message);
    void processScheduledNoteOffs(juce::AudioBuffer<float>& buffer, int& cursor, int blockNumSamples);
    void resetVoices();
    void setStatus(juce::String newStatus);

    AudioUnit samplerUnit = nullptr;
    juce::File extractedSoundFontFile;
    juce::File logFile;
    juce::String statusText = "SoundFont not loaded yet.";
    juce::String lastHostMidiText = "No host MIDI activity yet.";
    juce::String lastPreviewMidiText = "No preview keyboard activity yet.";
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int currentProgram = 0;
    int currentEmbeddedSoundFontIndex = 0;
    int minimumIncomingVelocity = 1;
    int maximumNoteLengthMs = 0;
    juce::int64 renderedSamples = 0;
    bool useExternalSoundFontFile = false;
    juce::File selectedSoundFontFile;
    juce::String currentSoundFontLabel = "Embedded LeapPad_Mainstream___Imagination_Desk.sf2";
    juce::File presetListSourceFile;
    int64_t presetListSourceSize = -1;
    juce::File loadedSoundFontFile;
    int loadedPresetIndex = -1;
    std::vector<EmbeddedSoundFontInfo> embeddedSoundFonts;
    std::vector<std::vector<PresetInfo>> embeddedPresetCache;
    std::vector<PresetInfo> presets;
    std::vector<LimitedNoteInfo> limitedNotes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeapPadSoundFontInstrumentAudioProcessor)
};
