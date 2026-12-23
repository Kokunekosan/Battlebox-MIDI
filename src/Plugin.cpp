#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <array>
#include <atomic>
#include <functional>

class Chip final : public juce::AudioProcessor {
 struct Voice { int note=-1; double phase=0, bend=0, age=0; int noise=0; float velocity=0, volume=1, expression=1; };
 std::array<Voice,4> v{}; std::array<float,32767> noise{}; std::array<float,93> metal{}; double rate=44100;
 std::array<juce::AudioParameterFloat*,5> levels{};
 std::array<juce::AudioParameterBool*,4> enabled{};
 juce::AudioParameterBool* japan=nullptr;
 std::array<juce::AudioParameterInt*,2> duty{};
 juce::AudioParameterBool* metallic=nullptr;
 std::array<juce::AudioParameterInt*,4> transpose{};
 std::array<std::atomic<bool>,4> active{};
 std::array<std::atomic<bool>,4> flash{};
 static constexpr int periods[16]={4,8,16,32,64,96,128,160,202,254,380,508,762,1016,2034,4068};
 int index(int ch) const { return ch==1?0:ch==2?1:ch==3?2:ch==10?3:-1; }
 void midi(const juce::MidiMessage& m) {
  int i=index(m.getChannel()); if(i<0)return; auto& x=v[(size_t)i];
  if(m.isNoteOn()) {x.note=m.getNoteNumber();x.velocity=m.getFloatVelocity();x.age=0;flash[(size_t)i].store(true);}
  else if(m.isNoteOff()) {if(x.note==m.getNoteNumber()) x.note=-1;}
  else if(m.isPitchWheel()) x.bend=(m.getPitchWheelValue()-8192)/8192.0*2;
  else if(m.isController()) {auto c=m.getControllerNumber();auto value=m.getControllerValue();if(c==7)x.volume=value/127.f;else if(c==11)x.expression=value/127.f;else if(c==120||c==123)x.note=-1;}
 }
 void render(juce::AudioBuffer<float>& b,int start,int end) {
  for(int s=start;s<end;++s) {double out=0; for(int i=0;i<4;++i) {auto& x=v[(size_t)i];if(x.note<0)continue;double val,env,gain;
   if(i==3) {int period=15-(((x.note+transpose[3]->get()+(int)std::nearbyint(x.bend)-48)%16+16)%16);double elapsed=x.age/rate;int p=period;
    if(period>=10&&period<=12)p=juce::jmax(0,period-juce::jmax(0,3-(int)(elapsed/.012)));
    double step=juce::jmin(30.,1789773.0/periods[p]/rate);x.phase+=step;int advance=(int)x.phase;x.phase-=advance;bool shortMode=metallic->get();x.noise=(x.noise+advance)%(shortMode?93:32767);val=shortMode?metal[(size_t)x.noise]:noise[(size_t)x.noise];
    double decay;if(period>=10&&period<=12){decay=.20;gain=.16;}else if(period>=4&&period<=9){decay=.13;gain=.12;}else{decay=.075;gain=.09;}env=juce::jmax(.10,std::exp(-elapsed/decay));
   } else {double freq=440.*std::pow(2.,(x.note+transpose[(size_t)i]->get()-69+x.bend)/12.);x.phase=std::fmod(x.phase+freq/rate,1.);static constexpr double widths[]={.125,.25,.5,.75};val=i==2?4*std::abs(x.phase-.5)-1:(x.phase<widths[duty[(size_t)i]->get()]?1.:-1.);gain=i==2?.30:.12;env=juce::jmin(1.,x.age/(rate*.004));}
   out+=val*env*gain*x.velocity*x.volume*x.expression*levels[(size_t)i]->get()*(enabled[(size_t)i]->get()?1.:0.);x.age+=1;
  } float value=(float)juce::jlimit(-1.,1.,out*(26000./32767.)*levels[4]->get());for(int c=0;c<b.getNumChannels();++c)b.setSample(c,s,value);}
 }
public:
 Chip():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)) {int state=1;for(auto& n:noise){n=(state&1)?1.f:-1.f;state=(state>>1)|(((state^(state>>1))&1)<<14);}state=1;for(auto& n:metal){n=(state&1)?1.f:-1.f;state=(state>>1)|(((state^(state>>6))&1)<<14);} const char* names[]={"Pulse 1","Pulse 2","Triangle","Noise","Master"};for(int i=0;i<5;++i){levels[(size_t)i]=new juce::AudioParameterFloat(juce::ParameterID("level"+juce::String(i),1),names[i],0.f,1.f,1.f);addParameter(levels[(size_t)i]);} for(int i=0;i<4;++i){enabled[(size_t)i]=new juce::AudioParameterBool(juce::ParameterID("enabled"+juce::String(i),1),juce::String(names[i])+" enabled",true);addParameter(enabled[(size_t)i]);}japan=new juce::AudioParameterBool(juce::ParameterID("japan",1),"Famicom palette",false);addParameter(japan);for(int i=0;i<2;++i){duty[(size_t)i]=new juce::AudioParameterInt(juce::ParameterID("duty"+juce::String(i),1),juce::String(names[i])+" duty",0,3,i+1);addParameter(duty[(size_t)i]);}metallic=new juce::AudioParameterBool(juce::ParameterID("metallic",1),"Short noise mode",false);addParameter(metallic);for(int i=0;i<4;++i){transpose[(size_t)i]=new juce::AudioParameterInt(juce::ParameterID("transpose"+juce::String(i),1),juce::String(names[i])+" pitch offset",-24,24,0);addParameter(transpose[(size_t)i]);}}
 const juce::String getName()const override{return "Battlebox Chip";}
 void prepareToPlay(double r,int)override{rate=r;for(auto& x:v)x=Voice{};for(auto& a:active)a.store(false);for(auto& a:flash)a.store(false);}
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()||l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& messages)override {juce::ScopedNoDenormals no; b.clear();int pos=0;for(const auto metadata:messages){int at=juce::jlimit(pos,b.getNumSamples(),metadata.samplePosition);render(b,pos,at);midi(metadata.getMessage());pos=at;}render(b,pos,b.getNumSamples());for(int i=0;i<4;++i)active[(size_t)i].store(v[(size_t)i].note>=0);}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;} double getTailLengthSeconds()const override{return 0;}
 int getNumPrograms()override{return 1;} int getCurrentProgram()override{return 0;} void setCurrentProgram(int)override{} const juce::String getProgramName(int)override{return {};} void changeProgramName(int,const juce::String&)override{}
 bool hasEditor()const override{return true;} juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock& d)override{juce::MemoryOutputStream o(d,false);for(auto* p:levels)o.writeFloat(p->get());for(auto* p:enabled)o.writeBool(p->get());o.writeBool(japan->get());for(auto* p:duty)o.writeInt(p->get());o.writeBool(metallic->get());for(auto* p:transpose)o.writeInt(p->get());} void setStateInformation(const void* data,int size)override{if(size<20)return;juce::MemoryInputStream in(data,(size_t)size,false);for(auto* p:levels)*p=juce::jlimit(0.f,1.f,in.readFloat());if(size>=25){for(auto* p:enabled)*p=in.readBool();*japan=in.readBool();}if(size>=50){for(auto* p:duty)*p=juce::jlimit(0,3,in.readInt());*metallic=in.readBool();for(auto* p:transpose)*p=juce::jlimit(-24,24,in.readInt());}else{*duty[0]=1;*duty[1]=2;*metallic=false;for(auto* p:transpose)*p=0;}}
 friend class ChipEditor;
};

class PanelButton final : public juce::Button {
public:
 enum Kind { round, power, theme, selector, controller, capsule };
 PanelButton(const juce::String& text, Kind k, bool& jp):Button(text),kind(k),japanese(jp) { setTooltip(text); }
 Kind kind; bool& japanese; bool on=true, lit=false; std::function<void(bool)> selectTheme;
 void mouseDown(const juce::MouseEvent& e) override {juce::Button::mouseDown(e);if(kind==selector&&selectTheme)selectTheme(e.x>=getWidth()/2);}
 void mouseDrag(const juce::MouseEvent& e) override {juce::Button::mouseDrag(e);if(kind==selector&&selectTheme)selectTheme(e.x>=getWidth()/2);}
 void paintButton(juce::Graphics& g, bool over, bool down) override {
  auto r=getLocalBounds().toFloat().reduced(2); const float y=down?2.f:0.f;
  auto edge=juce::Colour(0xff302c2c); auto base=japanese?juce::Colour(0xff86302f):juce::Colour(0xff555758);
  if(kind==controller){g.setColour(juce::Colour(0xff1a1919));g.fillEllipse(r.translated(0,2));auto red=juce::Colour(down?0xff8c1c27:0xffc32b3c);juce::ColourGradient grad(red.brighter(over?.25f:.12f),r.getTopLeft(),red.darker(.42f),r.getBottomLeft(),false);g.setGradientFill(grad);g.fillEllipse(r.translated(0,y).reduced(2));g.setColour(juce::Colours::white.withAlpha(.25f));g.drawEllipse(r.translated(0,y).reduced(3),1);return;}
  if(kind==capsule){g.setColour(juce::Colour(0xff171717));g.fillRoundedRectangle(r.translated(0,2),r.getHeight()/2);g.setColour(juce::Colour((down||!on)?0xff454545:0xff777777));g.fillRoundedRectangle(r.translated(0,y).reduced(2),r.getHeight()/2);g.setColour(juce::Colours::white.withAlpha(.2f));g.drawRoundedRectangle(r.translated(0,y).reduced(2),r.getHeight()/2,1);return;}
  if(kind==round){g.setColour(edge.withAlpha(.55f));g.fillEllipse(r.translated(0,3)); juce::ColourGradient grad(base.brighter(over?.55f:.35f),r.getTopLeft(),base.darker(.4f),r.getBottomLeft(),false);g.setGradientFill(grad);g.fillEllipse(r.translated(0,y));g.setColour(juce::Colours::white.withAlpha(.28f));g.drawEllipse(r.translated(0,y).reduced(1),1);g.setColour(juce::Colours::white);float cx=r.getCentreX(),cy=r.getCentreY()+y;g.drawLine(cx-5,cy,cx+5,cy,2.5f);if(getButtonText()=="+")g.drawLine(cx,cy-5,cx,cy+5,2.5f);return;}
  if(kind==theme){g.setColour(on?base:base.withAlpha(.16f));g.fillRect(r);g.setColour(on?juce::Colours::white:(japanese?juce::Colour(0xff642324):juce::Colour(0xff303234)));g.setFont(juce::FontOptions(10.f,juce::Font::bold));g.drawText(getButtonText(),r,juce::Justification::centred);return;}
  if(kind==selector){g.setColour(juce::Colour(0xff252525));g.fillRect(r.withHeight(11).withY(r.getCentreY()-5));g.setColour(juce::Colour(0xff777777));g.drawRect(r.withHeight(11).withY(r.getCentreY()-5),1);float knobX=japanese?r.getRight()-25:r.getX()+1;auto knob=juce::Rectangle<float>(knobX,r.getY()+1,24,r.getHeight()-2);g.setColour(juce::Colours::black);g.fillRect(knob);g.setColour(juce::Colour(0xff555555));g.drawRect(knob,1);for(int k=0;k<5;++k){g.setColour(juce::Colour(0xff666666));float x=knob.getX()+4+k*4.f;g.drawVerticalLine((int)x,knob.getY()+4,knob.getBottom()-4);}return;}
  g.setColour(edge);g.fillRoundedRectangle(r,2);auto inner=r.reduced(3);auto raised=on?0.f:2.f;juce::ColourGradient grad(juce::Colour(on?0xffababab:0xff676767),inner.getTopLeft(),juce::Colour(on?0xff696969:0xff404040),inner.getBottomLeft(),false);g.setGradientFill(grad);g.fillRoundedRectangle(inner.translated(0,raised).withHeight(inner.getHeight()-raised),1);g.setColour(juce::Colours::white.withAlpha(on?.35f:.12f));g.drawHorizontalLine((int)inner.getY()+1,inner.getX()+3,inner.getRight()-3);
  auto led=juce::Rectangle<float>(inner.getX()+8,inner.getCentreY()-5+raised,10,10);g.setColour(juce::Colour(lit?0xffff3831:0xff531b1b));g.fillRect(led);g.setColour(juce::Colours::black.withAlpha(.6f));g.drawRect(led,1);if(lit){g.setColour(juce::Colours::white.withAlpha(.55f));g.fillRect(led.reduced(3));}
  g.setColour(juce::Colours::white.withAlpha(.9f));g.setFont(juce::FontOptions(10.f,juce::Font::bold));g.drawText("MUTE",inner.translated(7,raised),juce::Justification::centred);
 }
};

class ChipPad final : public juce::Component {
public:
 explicit ChipPad(bool verticalOnly):vertical(verticalOnly){setMouseCursor(juce::MouseCursor::PointingHandCursor);setTitle(vertical?"Triangle pitch control":"Channel sound and pitch control");}
 std::function<void(int)> onDirection;
 bool hitTest(int x,int y) override {return (x>=24&&x<48&&y>=0&&y<72)||(!vertical&&x>=0&&x<72&&y>=24&&y<48);}
 void mouseDown(const juce::MouseEvent& e)override {int d=0;if(e.y<24)d=1;else if(e.y>=48)d=-1;else if(!vertical&&e.x<24)d=-2;else if(!vertical&&e.x>=48)d=2;if(d!=0){pressed=d;repaint();if(onDirection)onDirection(d);}}
 void mouseUp(const juce::MouseEvent&)override{pressed=0;repaint();}
 void paint(juce::Graphics& g)override {juce::Path cross;cross.addRectangle(24.f,0.f,24.f,72.f);if(!vertical)cross.addRectangle(0.f,24.f,72.f,24.f);g.setColour(juce::Colour(0xff101112));g.fillPath(cross,juce::AffineTransform::translation(0,2));g.setColour(juce::Colour(0xff292b2c));g.fillPath(cross);g.saveState();g.reduceClipRegion(cross);g.setColour(juce::Colours::white.withAlpha(.12f));g.drawRect(1,1,70,70,1);if(pressed){g.setColour(juce::Colours::white.withAlpha(.12f));if(pressed==1)g.fillRect(24,0,24,24);else if(pressed==-1)g.fillRect(24,48,24,24);else if(pressed==-2)g.fillRect(0,24,24,24);else g.fillRect(48,24,24,24);}g.restoreState();if(!vertical){g.setColour(juce::Colour(0xff1b1d1e));g.fillEllipse(29.f,29.f,14.f,14.f);}}
private: bool vertical;int pressed=0;
};

class ChipEditor final : public juce::AudioProcessorEditor, private juce::Timer {
 Chip& chip; bool japanese=false; std::array<std::unique_ptr<PanelButton>,5> minus,plus;std::array<std::unique_ptr<PanelButton>,4> power,select;std::array<std::unique_ptr<ChipPad>,4> pads;std::unique_ptr<PanelButton> us,jp,selector;std::array<int,4> flashTicks{};
 juce::Colour face() const {return japanese?juce::Colour(0xffe6d5ad):juce::Colour(0xffa7aaac);} juce::Colour ink()const{return japanese?juce::Colour(0xff642324):juce::Colour(0xff292b2e);}
 void change(int i,float delta){auto* p=chip.levels[(size_t)i];p->beginChangeGesture();p->setValueNotifyingHost(juce::jlimit(0.f,1.f,p->get()+delta));p->endChangeGesture();repaint();}
 void setInt(juce::AudioParameterInt* p,int value){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1((float)value));p->endChangeGesture();}
 void setBool(juce::AudioParameterBool* p,bool value){p->beginChangeGesture();p->setValueNotifyingHost(value?1.f:0.f);p->endChangeGesture();}
 void padChange(int i,int direction){if(direction==1||direction==-1){auto* p=chip.transpose[(size_t)i];setInt(p,juce::jlimit(-24,24,p->get()+direction));}else if(i<2){auto* p=chip.duty[(size_t)i];setInt(p,(p->get()+(direction>0?1:3))%4);}else if(i==3)setBool(chip.metallic,!chip.metallic->get());}
 void resetVoice(int i){setInt(chip.transpose[(size_t)i],0);if(i<2)setInt(chip.duty[(size_t)i],i+1);else if(i==3)setBool(chip.metallic,false);}
 void timerCallback()override{japanese=chip.japan->get();for(int i=0;i<4;++i){if(chip.flash[(size_t)i].exchange(false))flashTicks[(size_t)i]=4;else if(flashTicks[(size_t)i]>0)--flashTicks[(size_t)i];power[(size_t)i]->lit=chip.active[(size_t)i].load()||flashTicks[(size_t)i]>0;power[(size_t)i]->on=chip.enabled[(size_t)i]->get();power[(size_t)i]->repaint();}us->on=!japanese;jp->on=japanese;us->repaint();jp->repaint();selector->repaint();repaint();}
 void setTheme(bool value){chip.japan->beginChangeGesture();chip.japan->setValueNotifyingHost(value?1.f:0.f);chip.japan->endChangeGesture();japanese=value;repaint();}
public:
 ChipEditor(Chip& p):AudioProcessorEditor(p),chip(p){japanese=chip.japan->get();setResizable(false,false);
  for(int i=0;i<5;++i){minus[(size_t)i]=std::make_unique<PanelButton>(i==4?"-":"B",i==4?PanelButton::round:PanelButton::controller,japanese);plus[(size_t)i]=std::make_unique<PanelButton>(i==4?"+":"A",i==4?PanelButton::round:PanelButton::controller,japanese);addAndMakeVisible(*minus[(size_t)i]);addAndMakeVisible(*plus[(size_t)i]);minus[(size_t)i]->onClick=[this,i]{change(i,-.05f);};plus[(size_t)i]->onClick=[this,i]{change(i,.05f);};}
  for(int i=0;i<4;++i){pads[(size_t)i]=std::make_unique<ChipPad>(i==2);addAndMakeVisible(*pads[(size_t)i]);pads[(size_t)i]->onDirection=[this,i](int direction){padChange(i,direction);};select[(size_t)i]=std::make_unique<PanelButton>("Select",PanelButton::capsule,japanese);addAndMakeVisible(*select[(size_t)i]);select[(size_t)i]->onClick=[this,i]{resetVoice(i);};power[(size_t)i]=std::make_unique<PanelButton>("Start / mute",PanelButton::capsule,japanese);addAndMakeVisible(*power[(size_t)i]);power[(size_t)i]->onClick=[this,i]{auto* p=chip.enabled[(size_t)i];p->beginChangeGesture();p->setValueNotifyingHost(p->get()?0.f:1.f);p->endChangeGesture();};}
  us=std::make_unique<PanelButton>("US / NES",PanelButton::theme,japanese);jp=std::make_unique<PanelButton>("JP / FAMICOM",PanelButton::theme,japanese);selector=std::make_unique<PanelButton>("Shell selector",PanelButton::selector,japanese);addAndMakeVisible(*us);addAndMakeVisible(*jp);addAndMakeVisible(*selector);us->onClick=[this]{setTheme(false);};jp->onClick=[this]{setTheme(true);};selector->selectTheme=[this](bool value){if(value!=japanese)setTheme(value);};us->on=!japanese;jp->on=japanese;for(int i=0;i<4;++i)power[(size_t)i]->on=chip.enabled[(size_t)i]->get();setSize(760,405);startTimerHz(24);
 }
 void resized()override {for(int i=0;i<4;++i){int x=20+(i%2)*370,y=108+(i/2)*140;pads[(size_t)i]->setBounds(x+18,y+35,72,72);select[(size_t)i]->setBounds(x+108,y+77,47,20);power[(size_t)i]->setBounds(x+163,y+77,47,20);minus[(size_t)i]->setBounds(x+247,y+62,39,39);plus[(size_t)i]->setBounds(x+296,y+62,39,39);}minus[4]->setBounds(290,30,32,32);plus[4]->setBounds(389,30,32,32);us->setBounds(477,33,71,25);selector->setBounds(552,31,70,29);jp->setBounds(626,33,112,25);}
 void paint(juce::Graphics& g)override {
  auto f=face();g.fillAll(f.darker(.35f));g.setColour(f);g.fillRect(getLocalBounds().reduced(5));auto stripe=japanese?juce::Colour(0xff762a2a):juce::Colour(0xff343638);
  g.setColour(ink());g.setFont(juce::FontOptions(27.f,juce::Font::bold));g.drawText("BATTLEBOX",20,15,235,35,juce::Justification::centredLeft);g.setFont(juce::FontOptions(10.f,juce::Font::bold));g.drawText("FOUR-VOICE CHIP SYNTHESIZER",21,53,230,15,juce::Justification::centredLeft);g.drawText("MASTER",276,10,100,14,juce::Justification::centred);
  g.setColour(juce::Colour(0xff1b2020));g.fillRect(326,34,59,25);g.setColour(juce::Colour(0xffa9e0b4));g.setFont(juce::FontOptions(14.f,juce::Font::bold));g.drawText(juce::String(juce::roundToInt(chip.levels[4]->get()*100)),326,34,59,25,juce::Justification::centred);g.setColour(ink());g.setFont(juce::FontOptions(10.f,juce::Font::bold));g.drawText("SHELL",550,11,72,14,juce::Justification::centred);
  g.setColour(stripe);g.fillRect(5,80,getWidth()-10,12);g.setColour(japanese?juce::Colour(0xffb48d48):juce::Colour(0xffbb3030));g.fillRect(5,92,getWidth()-10,3);
  const char* names[]={"PULSE 1","PULSE 2","TRIANGLE","NOISE"};const char* sub[]={"MIDI 01","MIDI 02","MIDI 03","MIDI 10"};
  for(int i=0;i<4;++i){int x=20+(i%2)*370,y=108+(i/2)*140;g.setColour(f.darker(.48f));g.fillRoundedRectangle((float)x+3,(float)y+4,350,130,4);g.setColour(f.brighter(.05f));g.fillRoundedRectangle((float)x,(float)y,350,128,4);g.setColour(f.darker(.25f));g.drawRoundedRectangle((float)x,(float)y,350,128,4,2);g.setColour(stripe);g.fillRect(x+8,y+8,334,112);g.setColour(japanese?juce::Colour(0xffe7d4a8):juce::Colour(0xffd3d3d3));g.setFont(juce::FontOptions(13.f,juce::Font::bold));g.drawText(names[i],x+107,y+12,130,18,juce::Justification::centredLeft);g.setFont(juce::FontOptions(9.f,juce::Font::bold));g.drawText(sub[i],x+245,y+14,85,14,juce::Justification::centredRight);g.setColour(japanese?juce::Colour(0xffc7aa72):juce::Colour(0xff929597));for(int line=0;line<3;++line)g.fillRect(x+108,y+33+line*4,102,2);g.setColour(juce::Colour(0xff171d1c));g.fillRect(x+124,y+50,63,20);g.setColour(juce::Colour(0xffa9e0b4));g.setFont(juce::FontOptions(12.f,juce::Font::bold));g.drawText(juce::String(juce::roundToInt(chip.levels[(size_t)i]->get()*100)),x+124,y+50,63,20,juce::Justification::centred);g.setColour(juce::Colour(power[(size_t)i]->lit?0xffff3831:0xff5b1b1b));g.fillRect(x+196,y+55,9,9);g.setColour(japanese?juce::Colour(0xffe7d4a8):juce::Colour(0xffd3d3d3));g.setFont(juce::FontOptions(8.f,juce::Font::bold));g.drawText("SELECT",x+105,y+98,54,14,juce::Justification::centred);g.drawText("START",x+160,y+98,54,14,juce::Justification::centred);g.setColour(japanese?juce::Colour(0xffffdbbd):juce::Colour(0xffef6767));g.setFont(juce::FontOptions(12.f,juce::Font::bold));g.drawText("B",x+247,y+99,39,19,juce::Justification::centred);g.drawText("A",x+296,y+99,39,19,juce::Justification::centred);}
  g.setColour(ink().withAlpha(.7f));g.setFont(juce::FontOptions(9.f));g.drawText("RED LIGHT = MIDI ACTIVITY",22,386,260,14,juce::Justification::centredLeft);g.drawText("BATTLEBOX AUDIO",580,386,155,14,juce::Justification::centredRight);
 }
};
juce::AudioProcessorEditor* Chip::createEditor(){return new ChipEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Chip();}
