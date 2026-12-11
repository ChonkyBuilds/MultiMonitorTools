#pragma once

#include "MMT.hpp"
#include <QList>
#include <QSharedPointer>

class IVirtualDesktop;
class QString;

namespace MMT{

class Screen;
using DesktopPtr = QSharedPointer<IVirtualDesktop>;

class VirtualDesktop
{
public:
    static VirtualDesktop* instance();

public:
    virtual void initializeService() = 0;
    virtual void pinWindowsOnScreen(const QList<Screen*>& screens) = 0;
    virtual bool adjacentDesktopAvailable(Direction) = 0;
    virtual void moveToAdjacentDesktop(Direction, bool bringWindowInFocus = false) = 0;
    virtual DesktopPtr currentDesktop() = 0;
    virtual QString getDesktopName(const DesktopPtr&) = 0;
    virtual QList<DesktopPtr> getDesktops() = 0;
    virtual void moveWindowToDesktop(void* hwnd, const DesktopPtr& desktop) = 0;
    virtual DesktopPtr getDesktopByName(const QString& name) = 0;
    virtual void moveToDesktop(const DesktopPtr& desktop, bool bringWindowInFocus = false) = 0;

public:
    virtual void testFunction() = 0;

protected:
    VirtualDesktop() = default;
    ~VirtualDesktop() = default;
    VirtualDesktop(VirtualDesktop const&) = delete;
    void operator=(VirtualDesktop const&) = delete;
};
}
