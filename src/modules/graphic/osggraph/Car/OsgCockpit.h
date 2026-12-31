/***************************************************************************

    file      : OsgCockpit.h
    copyright : (C) 2026 OpenSimRacing
    license   : GNU General Public License, version 2 or later

 ***************************************************************************/

// Instruments of the driver's view: warning lights, gear, speed, dials, screen.
// Each car says in its own file which ones it has, and where. See contenu/README.md.

#ifndef OSGCOCKPIT_H
#define OSGCOCKPIT_H

#include <osg/Group>
#include <osg/Switch>

#include <memory>
#include <string>
#include <vector>

struct CarElt;
typedef struct CarElt tCarElt;

namespace osggraph {

class SDCockpit
{
public:
    explicit SDCockpit(tCarElt *car);
    ~SDCockpit();

    osg::Node *getNode() { return root.get(); }
    bool empty() const { return displays.empty(); }
    void update(bool visible, double now);

    struct Display;

private:
    double value(int signal) const;
    std::string text(int signal) const;
    unsigned int lamp(int signal, double now, float warning) const;
    void updateScreen(Display &d);
    void updateFuel();

    tCarElt *car;
    osg::ref_ptr<osg::Switch> root;
    std::vector<std::unique_ptr<Display> > displays;
    double last;             // time of the last update
    mutable double active[3];// last time when the ABS, the traction control and the ESP worked
    int fuelLap;             // to know how much a lap takes
    float fuelAtLap, fuelPerLap;
};

} // namespace osggraph

#endif
