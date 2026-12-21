#include "PluginEditor.h"
ProteinEditor::ProteinEditor(ProteinProcessor& p):AudioProcessorEditor(&p),processor(p){
 setSize(1020,570);
 title.setText("protein",juce::dontSendNotification);title.setFont(juce::FontOptions(35.0f,juce::Font::bold));addAndMakeVisible(title);
 subtitle.setText("WAVETABLE SYNTHESIS LAB  /  dyskonnekt",juce::dontSendNotification);subtitle.setFont(juce::FontOptions(12));addAndMakeVisible(subtitle);
 disclaimer.setText("EXPERIMENTAL DSP  |  UF2 inspection only  |  factory sound not yet emulated",juce::dontSendNotification);disclaimer.setJustificationType(juce::Justification::centred);addAndMakeVisible(disclaimer);
 addAndMakeVisible(theme);theme.onClick=[this]{dark=!dark;repaint();};
 const char* names[]={"WAVE 1","WAVE 2","OSC MIX","CUTOFF","RESONANCE","ATTACK","RELEASE","GAIN"};
 const char* ids[]={"wave1","wave2","mix","cutoff","res","attack","release","gain"};
 for(int i=0;i<8;++i){auto& k=knobs[size_t(i)];k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,94,21);addAndMakeVisible(k);attachments[size_t(i)]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,ids[i],k);auto& l=knobLabels[size_t(i)];l.setText(names[i],juce::dontSendNotification);l.setJustificationType(juce::Justification::centred);addAndMakeVisible(l);}
 resized();
}
void ProteinEditor::paint(juce::Graphics& g){
 auto bg=dark?juce::Colour(0xff20232a):juce::Colour(0xffd7d4c9);
 auto ink=dark?juce::Colour(0xffe8e4da):juce::Colour(0xff26282e);
 auto panel=dark?juce::Colour(0xff30343d):juce::Colour(0xffe3dfd4);
 auto stroke=dark?juce::Colour(0xff59616c):juce::Colour(0xff9d9d93);
 g.fillAll(bg);g.setColour(panel);g.fillRoundedRectangle(17,104,986,379,15);g.setColour(stroke);g.drawRoundedRectangle(17,104,986,379,15,1.2f);
 for(int i=0;i<4;++i){g.setColour(stroke.withAlpha(0.65f));g.drawRoundedRectangle(float(36+i*244),146,224,289,11,1);}
 g.setColour(dark?juce::Colour(0xff8aaebe):juce::Colour(0xff759ca9));g.fillRect(18,486,985,5);
 g.setColour(ink);g.setFont(juce::FontOptions(13,juce::Font::bold));
 const char* groups[]={"OSCILLATORS","TONE / FILTER","ENVELOPE","MASTER"};for(int i=0;i<4;++i)g.drawText(groups[i],43+i*244,161,210,23,juce::Justification::centred);
 for(auto& l:knobLabels)l.setColour(juce::Label::textColourId,ink);
 for(auto& k:knobs){k.setColour(juce::Slider::rotarySliderFillColourId, dark?juce::Colour(0xffcf8555):juce::Colour(0xffbc683d));k.setColour(juce::Slider::rotarySliderOutlineColourId,dark?juce::Colour(0xff607789):juce::Colour(0xff7c9dad));k.setColour(juce::Slider::thumbColourId,ink);k.setColour(juce::Slider::textBoxTextColourId,ink);k.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);}
 title.setColour(juce::Label::textColourId,ink);subtitle.setColour(juce::Label::textColourId,ink);disclaimer.setColour(juce::Label::textColourId,ink);
 theme.setColour(juce::TextButton::buttonColourId,dark?juce::Colour(0xff567280):juce::Colour(0xff829eac));
}
void ProteinEditor::resized(){title.setBounds(26,18,300,60);subtitle.setBounds(330,40,475,24);theme.setBounds(846,28,150,37);disclaimer.setBounds(18,506,985,35);
 for(int i=0;i<8;++i){int col=i/2,slot=i%2;int x=42+col*244;knobs[size_t(i)].setBounds(x+50,197+slot*112,116,99);knobLabels[size_t(i)].setBounds(x+35,274+slot*112,147,24);}
}
