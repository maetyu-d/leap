#include "PluginEditor.h"

LeapPadSoundFontInstrumentAudioProcessorEditor::LeapPadSoundFontInstrumentAudioProcessorEditor(LeapPadSoundFontInstrumentAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(920, 540);

    titleLabel.setText("LeapPad SoundFont Instrument", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    titleLabel.setFont(juce::FontOptions(30.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Embedded LeapPad libraries through Apple AUSampler", juce::dontSendNotification);
    subtitleLabel.setJustificationType(juce::Justification::centredLeft);
    subtitleLabel.setFont(juce::FontOptions(14.0f));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.7f));
    addAndMakeVisible(subtitleLabel);

    bodyLabel.setText(processorRef.getStatusText(), juce::dontSendNotification);
    bodyLabel.setJustificationType(juce::Justification::topLeft);
    bodyLabel.setFont(juce::FontOptions(13.5f));
    bodyLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.9f));
    addAndMakeVisible(bodyLabel);

    sourceLabel.setText(processorRef.getCurrentSoundFontLabel(), juce::dontSendNotification);
    sourceLabel.setJustificationType(juce::Justification::centredLeft);
    sourceLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    sourceLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(245, 232, 198));
    addAndMakeVisible(sourceLabel);

    auto styleLabel = [](juce::Label& label)
    {
        label.setJustificationType(juce::Justification::centredLeft);
        label.setFont(juce::FontOptions(13.5f, juce::Font::bold));
        label.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.78f));
    };

    auto styleCombo = [](juce::ComboBox& box)
    {
        box.setColour(juce::ComboBox::backgroundColourId, juce::Colour::fromRGBA(245, 244, 237, 225));
        box.setColour(juce::ComboBox::textColourId, juce::Colour::fromRGB(26, 31, 39));
        box.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        box.setColour(juce::ComboBox::arrowColourId, juce::Colour::fromRGB(116, 71, 47));
    };

    auto styleButton = [](juce::TextButton& button, juce::Colour colour)
    {
        button.setColour(juce::TextButton::buttonColourId, colour);
        button.setColour(juce::TextButton::buttonOnColourId, colour.brighter(0.1f));
        button.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    };

    auto styleSlider = [](juce::Slider& slider)
    {
        slider.setColour(juce::Slider::trackColourId, juce::Colour::fromRGB(242, 195, 106));
        slider.setColour(juce::Slider::thumbColourId, juce::Colour::fromRGB(252, 236, 187));
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB(242, 195, 106));
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGBA(245, 244, 237, 225));
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour::fromRGB(26, 31, 39));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    };

    soundFontLabel.setText("Embedded SF2", juce::dontSendNotification);
    styleLabel(soundFontLabel);
    addAndMakeVisible(soundFontLabel);

    const auto embeddedNames = processorRef.getEmbeddedSoundFontNames();

    for (int i = 0; i < embeddedNames.size(); ++i)
        soundFontBox.addItem(embeddedNames[i], i + 1);

    soundFontBox.setSelectedItemIndex(processorRef.getCurrentEmbeddedSoundFontIndex(), juce::dontSendNotification);
    soundFontBox.onChange = [this]
    {
        const auto selected = soundFontBox.getSelectedItemIndex();

        if (selected >= 0)
        {
            processorRef.setCurrentEmbeddedSoundFontIndex(selected);
            refreshProgramList();
            sourceLabel.setText(processorRef.getCurrentSoundFontLabel(), juce::dontSendNotification);
        }
    };
    styleCombo(soundFontBox);
    addAndMakeVisible(soundFontBox);

    presetLabel.setText("Preset", juce::dontSendNotification);
    styleLabel(presetLabel);
    addAndMakeVisible(presetLabel);

    refreshProgramList();
    presetBox.onChange = [this]
    {
        const auto selected = presetBox.getSelectedItemIndex();

        if (selected >= 0)
            processorRef.setCurrentProgram(selected);
    };
    styleCombo(presetBox);
    addAndMakeVisible(presetBox);

    velocityClampLabel.setText("Min Host Velocity", juce::dontSendNotification);
    styleLabel(velocityClampLabel);
    addAndMakeVisible(velocityClampLabel);

    velocityClampSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    velocityClampSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 24);
    velocityClampSlider.setRange(1, 127, 1);
    velocityClampSlider.setValue(processorRef.getMinimumIncomingVelocity(), juce::dontSendNotification);
    velocityClampSlider.onValueChange = [this]
    {
        processorRef.setMinimumIncomingVelocity(juce::roundToInt(velocityClampSlider.getValue()));
    };
    styleSlider(velocityClampSlider);
    addAndMakeVisible(velocityClampSlider);

    noteLengthLabel.setText("Max Note Length", juce::dontSendNotification);
    styleLabel(noteLengthLabel);
    addAndMakeVisible(noteLengthLabel);

    noteLengthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    noteLengthSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 24);
    noteLengthSlider.setRange(0, 5000, 10);
    noteLengthSlider.setTextValueSuffix(" ms");
    noteLengthSlider.setDoubleClickReturnValue(true, 0.0);
    noteLengthSlider.setValue(processorRef.getMaximumNoteLengthMs(), juce::dontSendNotification);
    noteLengthSlider.onValueChange = [this]
    {
        processorRef.setMaximumNoteLengthMs(juce::roundToInt(noteLengthSlider.getValue()));
    };
    styleSlider(noteLengthSlider);
    addAndMakeVisible(noteLengthSlider);

    loadButton.onClick = [this] { launchSoundFontChooser(); };
    styleButton(loadButton, juce::Colour::fromRGB(201, 108, 68));
    addAndMakeVisible(loadButton);

    embeddedButton.onClick = [this]
    {
        processorRef.useEmbeddedSoundFont();
        sourceLabel.setText(processorRef.getCurrentSoundFontLabel(), juce::dontSendNotification);
        soundFontBox.setSelectedItemIndex(processorRef.getCurrentEmbeddedSoundFontIndex(), juce::dontSendNotification);
        refreshProgramList();
    };
    styleButton(embeddedButton, juce::Colour::fromRGB(63, 122, 118));
    addAndMakeVisible(embeddedButton);

    keyboardComponent.setAvailableRange(24, 96);
    keyboardComponent.setKeyWidth(18.0f);
    keyboardComponent.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour::fromRGB(247, 243, 230));
    keyboardComponent.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour::fromRGB(39, 46, 54));
    keyboardComponent.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colours::black.withAlpha(0.25f));
    keyboardComponent.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour::fromRGBA(255, 210, 125, 120));
    keyboardComponent.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour::fromRGBA(255, 183, 76, 180));
    keyboardComponent.setColour(juce::MidiKeyboardComponent::textLabelColourId, juce::Colour::fromRGB(73, 59, 46));
    keyboardState.addListener(this);
    addAndMakeVisible(keyboardComponent);

    startTimerHz(8);
}

LeapPadSoundFontInstrumentAudioProcessorEditor::~LeapPadSoundFontInstrumentAudioProcessorEditor() = default;

void LeapPadSoundFontInstrumentAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient background(juce::Colour::fromRGB(19, 31, 55),
                                    0.0f,
                                    0.0f,
                                    juce::Colour::fromRGB(121, 67, 45),
                                    static_cast<float>(getWidth()),
                                    static_cast<float>(getHeight()),
                                    false);
    background.addColour(0.45, juce::Colour::fromRGB(53, 96, 96));
    background.addColour(0.78, juce::Colour::fromRGB(164, 113, 60));

    g.setGradientFill(background);
    g.fillAll();

    auto bounds = getLocalBounds().toFloat().reduced(16.0f);
    auto topPanel = bounds.removeFromTop(346.0f);
    auto keyboardPanel = bounds.reduced(0.0f, 4.0f);

    g.setColour(juce::Colours::white.withAlpha(0.09f));
    g.fillRoundedRectangle(topPanel, 24.0f);
    g.setColour(juce::Colours::black.withAlpha(0.15f));
    g.drawRoundedRectangle(topPanel, 24.0f, 1.2f);

    g.setColour(juce::Colours::black.withAlpha(0.12f));
    g.fillRoundedRectangle(keyboardPanel, 22.0f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(keyboardPanel, 22.0f, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.16f));
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText("Library", 34, 142, 120, 18, juce::Justification::centredLeft, false);
    g.drawText("Performance", 34, 230, 140, 18, juce::Justification::centredLeft, false);
    g.drawText("Keyboard Preview", 34, 362, 160, 18, juce::Justification::centredLeft, false);
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(26);
    auto topPanel = area.removeFromTop(330);
    auto keyboardPanel = area;

    titleLabel.setBounds(topPanel.removeFromTop(40));
    subtitleLabel.setBounds(topPanel.removeFromTop(22));
    topPanel.removeFromTop(8);
    sourceLabel.setBounds(topPanel.removeFromTop(26));
    topPanel.removeFromTop(12);
    bodyLabel.setBounds(topPanel.removeFromTop(86));
    topPanel.removeFromTop(14);

    auto buttonRow = topPanel.removeFromTop(34);
    loadButton.setBounds(buttonRow.removeFromLeft(140));
    buttonRow.removeFromLeft(12);
    embeddedButton.setBounds(buttonRow.removeFromLeft(176));
    topPanel.removeFromTop(14);

    auto soundFontRow = topPanel.removeFromTop(32);
    soundFontLabel.setBounds(soundFontRow.removeFromLeft(110));
    soundFontRow.removeFromLeft(12);
    soundFontBox.setBounds(soundFontRow.removeFromLeft(610));
    topPanel.removeFromTop(12);

    auto presetRow = topPanel.removeFromTop(32);
    presetLabel.setBounds(presetRow.removeFromLeft(110));
    presetRow.removeFromLeft(12);
    presetBox.setBounds(presetRow.removeFromLeft(610));
    topPanel.removeFromTop(12);

    auto clampRow = topPanel.removeFromTop(32);
    velocityClampLabel.setBounds(clampRow.removeFromLeft(136));
    clampRow.removeFromLeft(12);
    velocityClampSlider.setBounds(clampRow.removeFromLeft(360));
    topPanel.removeFromTop(12);

    auto noteLengthRow = topPanel.removeFromTop(32);
    noteLengthLabel.setBounds(noteLengthRow.removeFromLeft(136));
    noteLengthRow.removeFromLeft(12);
    noteLengthSlider.setBounds(noteLengthRow.removeFromLeft(360));

    keyboardComponent.setBounds(keyboardPanel.reduced(12, 28));
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::launchSoundFontChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>("Choose a SoundFont file",
                                                      juce::File{},
                                                      "*.sf2");

    const auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
    {
        const auto selectedFile = chooser.getResult();

        if (selectedFile.existsAsFile())
        {
            processorRef.loadExternalSoundFont(selectedFile);
            sourceLabel.setText(processorRef.getCurrentSoundFontLabel(), juce::dontSendNotification);
            refreshProgramList();
        }

        fileChooser.reset();
    });
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::timerCallback()
{
    bodyLabel.setText(processorRef.getStatusText(), juce::dontSendNotification);
    sourceLabel.setText(processorRef.getCurrentSoundFontLabel(), juce::dontSendNotification);
    if (soundFontBox.getSelectedItemIndex() != processorRef.getCurrentEmbeddedSoundFontIndex())
        soundFontBox.setSelectedItemIndex(processorRef.getCurrentEmbeddedSoundFontIndex(), juce::dontSendNotification);

    const auto names = processorRef.getProgramNames();

    if (presetBox.getNumItems() != names.size())
    {
        presetBox.clear();

        for (int i = 0; i < names.size(); ++i)
            presetBox.addItem(names[i], i + 1);
    }

    if (presetBox.getSelectedItemIndex() != processorRef.getCurrentProgram())
        presetBox.setSelectedItemIndex(processorRef.getCurrentProgram(), juce::dontSendNotification);

    if (juce::roundToInt(velocityClampSlider.getValue()) != processorRef.getMinimumIncomingVelocity())
        velocityClampSlider.setValue(processorRef.getMinimumIncomingVelocity(), juce::dontSendNotification);

    if (juce::roundToInt(noteLengthSlider.getValue()) != processorRef.getMaximumNoteLengthMs())
        noteLengthSlider.setValue(processorRef.getMaximumNoteLengthMs(), juce::dontSendNotification);
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::refreshProgramList()
{
    const auto names = processorRef.getProgramNames();
    presetBox.clear();

    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem(names[i], i + 1);

    presetBox.setSelectedItemIndex(processorRef.getCurrentProgram(), juce::dontSendNotification);
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::handleNoteOn(juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity)
{
    processorRef.previewNoteOn(midiChannel, midiNoteNumber, juce::jlimit(1, 127, juce::roundToInt(velocity * 127.0f)));
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::handleNoteOff(juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float)
{
    processorRef.previewNoteOff(midiChannel, midiNoteNumber);
}
