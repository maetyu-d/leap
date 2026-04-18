#pragma once

#include "PluginProcessor.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>

class LeapPadSoundFontInstrumentAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                             private juce::Timer,
                                                             private juce::MidiKeyboardStateListener
{
public:
    explicit LeapPadSoundFontInstrumentAudioProcessorEditor(LeapPadSoundFontInstrumentAudioProcessor&);
    ~LeapPadSoundFontInstrumentAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void launchSoundFontChooser();
    void timerCallback() override;
    void handleNoteOn(juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff(juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;

    LeapPadSoundFontInstrumentAudioProcessor& processorRef;
    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label bodyLabel;
    juce::Label sourceLabel;
    juce::Label soundFontLabel;
    juce::Label presetLabel;
    juce::Label velocityClampLabel;
    juce::Label noteLengthLabel;
    juce::TextButton loadButton { "Load SF2..." };
    juce::TextButton embeddedButton { "Use Embedded SF2" };
    juce::ComboBox soundFontBox;
    juce::ComboBox presetBox;
    juce::Slider velocityClampSlider;
    juce::Slider noteLengthSlider;
    juce::MidiKeyboardState keyboardState;
    juce::MidiKeyboardComponent keyboardComponent { keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard };
    std::unique_ptr<juce::FileChooser> fileChooser;

    void refreshProgramList();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeapPadSoundFontInstrumentAudioProcessorEditor)
};
