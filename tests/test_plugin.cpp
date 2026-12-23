#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <memory>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(){
 std::cerr<<"init\n";
 juce::ScopedJuceInitialiser_GUI init;
 std::cerr<<"construct\n";
 std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
 std::cerr<<"prepare\n";
 p->setPlayConfigDetails(0,2,44100,512);p->prepareToPlay(44100,512);
 auto &params=p->getParameters();if(params.size()!=10)return 1;
 for(int i=0;i<4;++i){std::cerr<<"voice "<<i<<"\n";int channels[]={1,2,3,10};juce::AudioBuffer<float>b(2,512);juce::MidiBuffer m;m.addEvent(juce::MidiMessage::noteOn(channels[i],60,(juce::uint8)100),0);p->processBlock(b,m);if(b.getMagnitude(0,0,512)<.001f){std::cerr<<"silent channel "<<i;return 2;}params[5+i]->setValueNotifyingHost(0);m.clear();p->processBlock(b,m);if(b.getMagnitude(0,0,512)>.00001f){std::cerr<<"mute failed "<<i;return 3;}m.addEvent(juce::MidiMessage::noteOff(channels[i],60),0);p->processBlock(b,m);params[5+i]->setValueNotifyingHost(1);}
 std::cerr<<"state\n";
 params[5]->setValueNotifyingHost(0);params[9]->setValueNotifyingHost(1);params[0]->setValueNotifyingHost(.55f);juce::MemoryBlock saved;p->getStateInformation(saved);std::unique_ptr<juce::AudioProcessor> q(createPluginFilter());q->setStateInformation(saved.getData(),(int)saved.getSize());auto &restored=q->getParameters();if(restored[5]->getValue()!=0||restored[9]->getValue()!=1||std::abs(restored[0]->getValue()-.55f)>.01f)return 4;
 std::cerr<<"editor\n";std::unique_ptr<juce::AudioProcessorEditor> editor(q->createEditor());std::cerr<<"editor created\n";if(!editor||editor->getWidth()!=760)return 5;
 auto image=editor->createComponentSnapshot(editor->getLocalBounds());std::cerr<<"snapshot created\n";juce::PNGImageFormat png;juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile("battlebox-panel-jp.png"));if(output.openedOk())png.writeImageToStream(image,output);params[9]->setValueNotifyingHost(0);std::unique_ptr<juce::AudioProcessorEditor> us(p->createEditor());auto usImage=us->createComponentSnapshot(us->getLocalBounds());juce::FileOutputStream usOutput(juce::File::getCurrentWorkingDirectory().getChildFile("battlebox-panel-us.png"));if(usOutput.openedOk())png.writeImageToStream(usImage,usOutput);
 std::cout<<"Four MIDI voices, mutes, state restoration and editor construction passed.\n";
}
