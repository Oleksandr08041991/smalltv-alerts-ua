#pragma once
#include "Mode.h"
#include "../companion/Eyes.h"
#include "../companion/Pet.h"
class MascotMode : public DisplayMode {
public:
 const char* id() const override {return "mascot";}
 uint8_t modeConst() const override {return MODE_MASCOT;}
 void begin(const Settings&) override;
 void invalidate(const Settings& s) override {begin(s);}
 void wake(const Settings&) override {painted_=false;}
 void service(const Settings&) override;
 void tick(const Settings&,bool dedicated);
 bool overlayActive() const;
 void renderOverlay(const Settings&);
 const companion::Pet& pet()const{return pet_;}
 bool interact(companion::Action a);
private:
 companion::Pet pet_;
 bool petLoaded_=false,dirty_=false;
 uint32_t lastMinute_=0,lastSave_=0,lastAction_=0;
 bool isNight()const;
 void loadPet();
 void savePet();
 companion::Eyes eyes_;
 companion::Pose previous_[2];
 bool painted_=false,active_=false;
 uint32_t nextFrame_=0,nextBlink_=0,nextGesture_=0,nextPopup_=0,until_=0;
 uint8_t gesture_=0,spontaneous_=0;
 uint32_t nextMood_=0;
};
extern MascotMode g_mascotMode;
