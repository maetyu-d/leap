#include "PluginEditor.h"

LeapPadSoundFontInstrumentAudioProcessorEditor::LeapPadSoundFontInstrumentAudioProcessorEditor(LeapPadSoundFontInstrumentAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(960, 620);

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
    bodyLabel.setFont(juce::FontOptions(13.0f));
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
    auto topPanel = bounds.removeFromTop(404.0f);
    auto keyboardPanel = bounds.reduced(0.0f, 4.0f);
    auto contentArea = topPanel.reduced(16.0f);
    auto headerArea = contentArea.removeFromTop(86.0f);
    auto statusArea = contentArea.removeFromTop(64.0f);
    contentArea.removeFromTop(12.0f);
    auto buttonArea = contentArea.removeFromTop(34.0f);
    contentArea.removeFromTop(14.0f);
    auto libraryArea = contentArea.removeFromTop(76.0f);
    contentArea.removeFromTop(14.0f);
    auto filterArea = contentArea.removeFromTop(60.0f);

    g.setColour(juce::Colours::white.withAlpha(0.09f));
    g.fillRoundedRectangle(topPanel, 24.0f);
    g.setColour(juce::Colours::black.withAlpha(0.15f));
    g.drawRoundedRectangle(topPanel, 24.0f, 1.2f);

    g.setColour(juce::Colours::black.withAlpha(0.12f));
    g.fillRoundedRectangle(keyboardPanel, 22.0f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(keyboardPanel, 22.0f, 1.0f);

    auto drawCard = [&g](juce::Rectangle<float> area, juce::Colour fill, juce::Colour outline)
    {
        g.setColour(fill);
        g.fillRoundedRectangle(area, 16.0f);
        g.setColour(outline);
        g.drawRoundedRectangle(area, 16.0f, 1.0f);
    };

    drawCard(statusArea, juce::Colours::black.withAlpha(0.10f), juce::Colours::white.withAlpha(0.06f));
    drawCard(buttonArea, juce::Colours::black.withAlpha(0.06f), juce::Colours::white.withAlpha(0.04f));
    drawCard(libraryArea, juce::Colours::black.withAlpha(0.08f), juce::Colours::white.withAlpha(0.05f));

    auto leftFilterCard = filterArea.removeFromLeft(filterArea.getWidth() * 0.5f - 10.0f);
    filterArea.removeFromLeft(20.0f);
    auto rightFilterCard = filterArea;
    drawCard(leftFilterCard, juce::Colour::fromRGBA(222, 170, 74, 36), juce::Colour::fromRGBA(255, 222, 153, 70));
    drawCard(rightFilterCard, juce::Colour::fromRGBA(88, 164, 149, 34), juce::Colour::fromRGBA(176, 229, 216, 62));

    g.setColour(juce::Colours::white.withAlpha(0.16f));
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText("Status", 34, 104, 120, 18, juce::Justification::centredLeft, false);
    g.drawText("Library", 34, 166, 120, 18, juce::Justification::centredLeft, false);
    g.drawText("Performance Filters", 34, 256, 160, 18, juce::Justification::centredLeft, false);
    g.drawText("Keyboard Preview", 34, 420, 160, 18, juce::Justification::centredLeft, false);

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawLine(34.0f, headerArea.getBottom() + 6.0f, static_cast<float>(getWidth() - 34), headerArea.getBottom() + 6.0f, 1.0f);
}

void LeapPadSoundFontInstrumentAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(26);
    auto topPanel = area.removeFromTop(390);
    auto keyboardPanel = area;

    titleLabel.setBounds(topPanel.removeFromTop(40));
    subtitleLabel.setBounds(topPanel.removeFromTop(22));
    topPanel.removeFromTop(8);
    sourceLabel.setBounds(topPanel.removeFromTop(26));
    topPanel.removeFromTop(12);
    bodyLabel.setBounds(topPanel.removeFromTop(54));
    topPanel.removeFromTop(14);

    auto buttonRow = topPanel.removeFromTop(34);
    buttonRow.removeFromLeft(12);
    loadButton.setBounds(buttonRow.removeFromLeft(148));
    buttonRow.removeFromLeft(14);
    embeddedButton.setBounds(buttonRow.removeFromLeft(182));
    topPanel.removeFromTop(14);

    auto soundFontRow = topPanel.removeFromTop(32);
    soundFontLabel.setBounds(soundFontRow.removeFromLeft(110));
    soundFontRow.removeFromLeft(12);
    soundFontBox.setBounds(soundFontRow.removeFromLeft(640));
    topPanel.removeFromTop(12);

    auto presetRow = topPanel.removeFromTop(32);
    presetLabel.setBounds(presetRow.removeFromLeft(110));
    presetRow.removeFromLeft(12);
    presetBox.setBounds(presetRow.removeFromLeft(640));
    topPanel.removeFromTop(12);

    auto filtersRow = topPanel.removeFromTop(60);
    auto leftFilter = filtersRow.removeFromLeft(filtersRow.getWidth() / 2 - 10);
    filtersRow.removeFromLeft(20);
    auto rightFilter = filtersRow;

    leftFilter.reduce(12, 6);
    velocityClampLabel.setBounds(leftFilter.removeFromTop(18));
    leftFilter.removeFromTop(6);
    velocityClampSlider.setBounds(leftFilter.removeFromTop(30));

    rightFilter.reduce(12, 6);
    noteLengthLabel.setBounds(rightFilter.removeFromTop(18));
    rightFilter.removeFromTop(6);
    noteLengthSlider.setBounds(rightFilter.removeFromTop(30));

    keyboardComponent.setBounds(keyboardPanel.reduced(12, 22));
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
