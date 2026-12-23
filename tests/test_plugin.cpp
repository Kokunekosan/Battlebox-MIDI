#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(){
 std::cerr<<"init\n";
 juce::ScopedJuceInitialiser_GUI init;
 std::cerr<<"construct\n";
 std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
 std::cerr<<"prepare\n";
 p->setPlayConfigDetails(0,2,44100,512);p->prepareToPlay(44100,512);
 auto &params=p->getParameters();if(params.size()!=17)return 1;
 for(int i=0;i<4;++i){std::cerr<<"voice "<<i<<"\n";int channels[]={1,2,3,10};juce::AudioBuffer<float>b(2,512);juce::MidiBuffer m;m.addEvent(juce::MidiMessage::noteOn(channels[i],60,(juce::uint8)100),0);p->processBlock(b,m);if(b.getMagnitude(0,0,512)<.001f){std::cerr<<"silent channel "<<i;return 2;}params[5+i]->setValueNotifyingHost(0);m.clear();p->processBlock(b,m);if(b.getMagnitude(0,0,512)>.00001f){std::cerr<<"mute failed "<<i;return 3;}m.addEvent(juce::MidiMessage::noteOff(channels[i],60),0);p->processBlock(b,m);params[5+i]->setValueNotifyingHost(1);}
 std::cerr<<"state\n";
 params[5]->setValueNotifyingHost(0);params[9]->setValueNotifyingHost(1);params[0]->setValueNotifyingHost(.55f);params[10]->setValueNotifyingHost(1.f);params[12]->setValueNotifyingHost(1.f);params[13]->setValueNotifyingHost(.75f);juce::MemoryBlock saved;p->getStateInformation(saved);std::unique_ptr<juce::AudioProcessor> q(createPluginFilter());q->setStateInformation(saved.getData(),(int)saved.getSize());auto &restored=q->getParameters();if(restored[5]->getValue()!=0||restored[9]->getValue()!=1||std::abs(restored[0]->getValue()-.55f)>.01f||restored[10]->getValue()!=1.f||restored[12]->getValue()!=1.f||std::abs(restored[13]->getValue()-.75f)>.01f)return 4;
 std::unique_ptr<juce::AudioProcessor> old(createPluginFilter());old->setStateInformation(saved.getData(),25);auto& oldParams=old->getParameters();if(oldParams[5]->getValue()!=0||std::abs(oldParams[10]->getValue()-1.f/3.f)>.01f||oldParams[12]->getValue()!=0.f||std::abs(oldParams[13]->getValue()-.5f)>.01f)return 6;
 auto renderNote=[&](int channel,int parameter,float setting){std::unique_ptr<juce::AudioProcessor> s(createPluginFilter());s->setPlayConfigDetails(0,2,44100,2048);s->prepareToPlay(44100,2048);s->getParameters()[parameter]->setValueNotifyingHost(setting);juce::AudioBuffer<float> a(2,2048);juce::MidiBuffer m;m.addEvent(juce::MidiMessage::noteOn(channel,60,(juce::uint8)100),0);s->processBlock(a,m);return a;};
 auto narrow=renderNote(1,10,0.f);auto wide=renderNote(1,10,2.f/3.f);if(std::equal(narrow.getReadPointer(0),narrow.getReadPointer(0)+2048,wide.getReadPointer(0)))return 7;auto hiss=renderNote(10,12,0.f);auto buzz=renderNote(10,12,1.f);if(std::equal(hiss.getReadPointer(0),hiss.getReadPointer(0)+2048,buzz.getReadPointer(0)))return 8;auto pitched=renderNote(3,15,.75f);auto normal=renderNote(3,15,.5f);if(std::equal(pitched.getReadPointer(0),pitched.getReadPointer(0)+2048,normal.getReadPointer(0)))return 9;
 std::cerr<<"editor\n";std::unique_ptr<juce::AudioProcessorEditor> editor(q->createEditor());std::cerr<<"editor created\n";if(!editor||editor->getWidth()!=760)return 5;
 std::vector<juce::Component*> pads;for(int i=0;i<editor->getNumChildComponents();++i){auto* child=editor->getChildComponent(i);if(child->getTitle()=="Channel sound and pitch control"||child->getTitle()=="Triangle pitch control")pads.push_back(child);}if(pads.size()!=4||pads[2]->hitTest(3,36)||!pads[2]->hitTest(36,3)||!pads[0]->hitTest(3,36))return 10;
 auto click=[&](juce::Component* component,float x,float y){auto now=juce::Time::getCurrentTime();auto source=juce::Desktop::getInstance().getMainMouseSource();juce::MouseEvent e(source,{x,y},juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),0.f,0.f,0.f,0.f,0.f,component,component,now,{x,y},now,1,false);component->mouseDown(e);component->mouseUp(e);};
 click(pads[0],65,36);if(restored[10]->getValue()!=0.f)return 11;click(pads[2],36,5);if(restored[15]->getValue()<=.5f)return 12;click(pads[3],5,36);if(restored[12]->getValue()!=0.f)return 13;
 std::vector<juce::Button*> starts,selects,as,bs;for(int i=0;i<editor->getNumChildComponents();++i){auto* button=dynamic_cast<juce::Button*>(editor->getChildComponent(i));if(!button)continue;if(button->getName()=="Start / mute")starts.push_back(button);else if(button->getName()=="Select")selects.push_back(button);else if(button->getName()=="A")as.push_back(button);else if(button->getName()=="B")bs.push_back(button);}if(starts.size()!=4||selects.size()!=4||as.size()!=4||bs.size()!=4)return 14;starts[0]->onClick();if(restored[5]->getValue()!=1.f)return 15;as[0]->onClick();if(std::abs(restored[0]->getValue()-.60f)>.01f)return 16;bs[0]->onClick();if(std::abs(restored[0]->getValue()-.55f)>.01f)return 17;selects[0]->onClick();if(std::abs(restored[10]->getValue()-1.f/3.f)>.01f||std::abs(restored[13]->getValue()-.5f)>.01f)return 18;
 auto image=editor->createComponentSnapshot(editor->getLocalBounds());std::cerr<<"snapshot created\n";juce::PNGImageFormat png;juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile("battlebox-panel-jp.png"));if(output.openedOk()){output.setPosition(0);output.truncate();png.writeImageToStream(image,output);}params[9]->setValueNotifyingHost(0);std::unique_ptr<juce::AudioProcessorEditor> us(p->createEditor());auto usImage=us->createComponentSnapshot(us->getLocalBounds());juce::FileOutputStream usOutput(juce::File::getCurrentWorkingDirectory().getChildFile("battlebox-panel-us.png"));if(usOutput.openedOk()){usOutput.setPosition(0);usOutput.truncate();png.writeImageToStream(usImage,usOutput);}
 std::cout<<"Four MIDI voices, pulse widths, metallic noise, pitch offset, mutes, old and new state restoration, and editor construction passed.\n";
}
