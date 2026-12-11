#include "VirtualDesktopInterface.hpp"
#include "VirtualDesktop_Win11_23.hpp"
#include "VirtualDesktop_Win11_23H2.hpp"
#include <qDebug>
#include <versionhelpers.h>
#include <Hstring.h>
#include <winstring.h>

template <typename T>
class VirtualDesktopInterfaceWrapper : public VirtualDesktopInterface
{
public:
    VirtualDesktopInterfaceWrapper() {}
    ~VirtualDesktopInterfaceWrapper() {}

    GUID getId(IVirtualDesktop* desktop) override
    {
        return static_cast<T*>(static_cast<IUnknown*>(desktop))->GetID();
    }

    bool isViewVisible(IVirtualDesktop* desktop, IApplicationView* view) override
    {
        BOOL result = FALSE;
        static_cast<T*>(static_cast<IUnknown*>(desktop))->IsViewVisible(view, &result);
        return result != FALSE;
    }

    QString getName(IVirtualDesktop* desktop) override
    {
        HSTRING hstr;
        auto result = static_cast<T*>(static_cast<IUnknown*>(desktop))->GetName(&hstr);
        if (FAILED(result))
        {
            return QString();
        }
        UINT32 length;
        auto stringBuffer = WindowsGetStringRawBuffer(hstr, &length);
        auto name = QString::fromStdWString(std::wstring(stringBuffer, length));
        WindowsDeleteString(hstr); 
        return name;
    }
};

template <typename T>
class VirtualDesktopPinnedAppsWrapper : public VirtualDesktopPinnedApps
{
private:
    CComPtr<T> wrapped;
public:
    VirtualDesktopPinnedAppsWrapper(T* w) : wrapped(w) {}
    bool isViewPinned(IApplicationView* view) override
    {
        BOOL result = FALSE;

        wrapped->IsViewPinned(view, &result);
        return (result != FALSE);
    }
    int pinView(IApplicationView* view) override
    {
        return wrapped->PinView(view);
    }
    int unpinView(IApplicationView* view) override
    {
        return wrapped->UnpinView(view);
    }
    ~VirtualDesktopPinnedAppsWrapper() {}
};

template <typename T>
class ApplicationViewCollectionWrapper : public ApplicationViewCollection
{
private:
    CComPtr<T> wrapped;
public:
    ApplicationViewCollectionWrapper(T* w) : wrapped(w) {}
    CComPtr<IApplicationView> getViewForHwnd(HWND hwnd) override
    {
        CComPtr<IApplicationView> view;
        wrapped->GetViewForHwnd(hwnd, &view);
        return view;
    }
    ~ApplicationViewCollectionWrapper() {}
};

template <typename T>
class VirtualDesktopManagerInternalWrapper : public VirtualDesktopManagerInternal
{
private:
    CComPtr<T> wrapped;
public:
    VirtualDesktopManagerInternalWrapper(T* w) : wrapped(w) {}
    void moveViewToDesktop(IApplicationView* view, IVirtualDesktop* desktop) override
    {
        wrapped->MoveViewToDesktop(view, desktop);
    }    
    CComPtr<IVirtualDesktop> getCurrentDesktop() override
    {
        CComPtr<IVirtualDesktop> vd;
        wrapped->GetCurrentDesktop(&vd);
        return vd;
    }
    void switchDesktopWithAnimation(IVirtualDesktop* desktop) override
    {
        wrapped->SwitchDesktopWithAnimation(desktop);
    }
    CComPtr<IVirtualDesktop> getAdjacentDesktop(IVirtualDesktop* from, int direction) override
    {
        CComPtr<IVirtualDesktop> adjacent;
        wrapped->GetAdjacentDesktop(from, direction, &adjacent);
        return adjacent;
    }
    void switchDesktop(IVirtualDesktop* desktop)
    {
        wrapped->SwitchDesktop(desktop);
    }
    ~VirtualDesktopManagerInternalWrapper() {}
};

struct Win11_23Api
{
    using PinnedApps = Win11_23::IVirtualDesktopPinnedApps;
    using ViewCollection = Win11_23::IApplicationViewCollection;
    using ManagerInternal = Win11_23::IVirtualDesktopManagerInternal;
    using DesktopInterface = Win11_23::IVirtualDesktopInterface;
    static inline const CLSID& immersiveShell = Win11_23::CLSID_ImmersiveShell;
    static inline const CLSID& pinnedAppsService = Win11_23::CLSID_IVirtualDesktopPinnedApps;
    static inline const CLSID& viewCollectionService = Win11_23::CLSID_IApplicationViewCollection;
    static inline const CLSID& managerInternalService = Win11_23::CLSID_IVirtualDesktopManagerInternal;
};

struct Win11_23H2Api
{
    using PinnedApps = Win11_23H2::IVirtualDesktopPinnedApps;
    using ViewCollection = Win11_23H2::IApplicationViewCollection;
    using ManagerInternal = Win11_23H2::IVirtualDesktopManagerInternal;
    using DesktopInterface = Win11_23H2::IVirtualDesktopInterface;
    static inline const CLSID& immersiveShell = Win11_23H2::CLSID_ImmersiveShell;
    static inline const CLSID& pinnedAppsService = Win11_23H2::CLSID_IVirtualDesktopPinnedApps;
    static inline const CLSID& viewCollectionService = Win11_23H2::CLSID_IApplicationViewCollection;
    static inline const CLSID& managerInternalService = Win11_23H2::CLSID_IVirtualDesktopManagerInternal;
};

template <typename Api>
bool getVirtualDesktopServiceImpl(VirtualDesktopPinnedApps*& virtualDesktopPinnedApps, ApplicationViewCollection*& applicationViewCollection, VirtualDesktopManagerInternal*& virtualDesktopManagerInternal, VirtualDesktopInterface*& virtualDesktopInterface)
{
    virtualDesktopPinnedApps = nullptr;
    applicationViewCollection = nullptr;
    virtualDesktopManagerInternal = nullptr;
    virtualDesktopInterface = nullptr;

    CComPtr<IServiceProvider> serviceProvider;
    HRESULT hr = ::CoCreateInstance(Api::immersiveShell, nullptr, CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&serviceProvider));
    if (FAILED(hr))
    {
        qCritical() << "ImmersiveShell creation failed:" << Qt::hex << Qt::showbase << static_cast<quint32>(hr);
        return false;
    }

    CComPtr<typename Api::PinnedApps> pinnedApps;
    hr = serviceProvider->QueryService(Api::pinnedAppsService, &pinnedApps);
    if (FAILED(hr) || !pinnedApps)
    {
        qCritical() << "IVirtualDesktopPinnedApps not available:" << Qt::hex << Qt::showbase << static_cast<quint32>(hr);
        return false;
    }

    CComPtr<typename Api::ViewCollection> viewCollection;
    hr = serviceProvider->QueryService(Api::viewCollectionService, &viewCollection);
    if (FAILED(hr) || !viewCollection)
    {
        qCritical() << "IApplicationViewCollection not available:" << Qt::hex << Qt::showbase << static_cast<quint32>(hr);
        return false;
    }

    CComPtr<typename Api::ManagerInternal> managerInternal;
    hr = serviceProvider->QueryService(Api::managerInternalService, &managerInternal);
    if (FAILED(hr) || !managerInternal)
    {
        qCritical() << "IVirtualDesktopManagerInternal not available:" << Qt::hex << Qt::showbase << static_cast<quint32>(hr);
        return false;
    }

    // Each wrapper's CComPtr member takes its own reference; the locals above release theirs on return.
    virtualDesktopPinnedApps = new VirtualDesktopPinnedAppsWrapper<typename Api::PinnedApps>(pinnedApps);
    applicationViewCollection = new ApplicationViewCollectionWrapper<typename Api::ViewCollection>(viewCollection);
    virtualDesktopManagerInternal = new VirtualDesktopManagerInternalWrapper<typename Api::ManagerInternal>(managerInternal);
    virtualDesktopInterface = new VirtualDesktopInterfaceWrapper<typename Api::DesktopInterface>();
    return true;
}

int getBuildNumberFromRegistry()
{
    HKEY key;
    WCHAR value[255];
    DWORD value_length = 255;
    unsigned long type = REG_SZ;
    RegOpenKeyW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", &key);
    RegQueryValueExW(key, L"CurrentBuildNumber", NULL, &type, (LPBYTE)&value, &value_length);
    RegCloseKey(key);

    return std::stoi(std::wstring(value));
}

int getUpdateBuildVersionFromRegistry()
{
    HKEY hKey;
    DWORD buffer;
    LONG result;
    unsigned long type = REG_DWORD, size = 1024;
    RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_READ, &hKey);
    RegQueryValueExW(hKey, L"UBR", NULL, &type, (LPBYTE)&buffer, &size);
    RegCloseKey(hKey);
    return buffer;
}

bool getVirtualDesktopService(VirtualDesktopPinnedApps*& virtualDesktopPinnedApps, ApplicationViewCollection*& applicationViewCollection, VirtualDesktopManagerInternal*& virtualDesktopManagerInternal, VirtualDesktopInterface*& virtualDesktopInterface)
{
    int buildNumber = getBuildNumberFromRegistry();
    int buildVersion = getUpdateBuildVersionFromRegistry();
    qDebug() << QString("windows version = %1.%2").arg(buildNumber).arg(buildVersion);

    if (buildNumber > 22631 || ( buildNumber == 22631 && buildVersion >= 3085))
    {
        return getVirtualDesktopServiceImpl<Win11_23H2Api>(virtualDesktopPinnedApps, applicationViewCollection, virtualDesktopManagerInternal, virtualDesktopInterface);
    }
    else
    {
        return getVirtualDesktopServiceImpl<Win11_23Api>(virtualDesktopPinnedApps, applicationViewCollection, virtualDesktopManagerInternal, virtualDesktopInterface);
    }

}
