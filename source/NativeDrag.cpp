#include "NativeDrag.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <ole2.h>
 #include <shlobj.h>
 #include <shobjidl.h>
 #pragma comment (lib, "ole32.lib")
 #pragma comment (lib, "shell32.lib")
 #pragma comment (lib, "uuid.lib")

namespace
{
    // Minimal drop source: keep dragging while the left button is down, cancel on Escape,
    // and let Windows draw the standard cursors.
    struct DropSource final : public IDropSource
    {
        LONG refs = 1;
        HRESULT __stdcall QueryInterface (REFIID riid, void** ppv) override
        {
            if (riid == IID_IUnknown || riid == IID_IDropSource) { *ppv = static_cast<IDropSource*> (this); AddRef(); return S_OK; }
            *ppv = nullptr; return E_NOINTERFACE;
        }
        ULONG __stdcall AddRef() override  { return (ULONG) InterlockedIncrement (&refs); }
        ULONG __stdcall Release() override { const auto r = InterlockedDecrement (&refs); if (r == 0) delete this; return (ULONG) r; }
        HRESULT __stdcall QueryContinueDrag (BOOL escape, DWORD keys) override
        {
            if (escape) return DRAGDROP_S_CANCEL;
            if ((keys & (MK_LBUTTON | MK_RBUTTON)) == 0) return DRAGDROP_S_DROP;
            return S_OK;
        }
        HRESULT __stdcall GiveFeedback (DWORD) override { return DRAGDROP_S_USEDEFAULTCURSORS; }
    };
}

bool shamanape::dragFileToHost (const juce::File& file, juce::Component* source)
{
    if (! file.existsAsFile()) return false;

    const HRESULT oleInit = OleInitialize (nullptr);      // S_FALSE if this thread already has OLE: fine

    // the shell's data object for the file (CF_HDROP + shell IDList), the same one Explorer uses
    IDataObject* data = nullptr;
    PIDLIST_ABSOLUTE pidl = ILCreateFromPathW (file.getFullPathName().toWideCharPointer());
    if (pidl != nullptr)
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED (SHCreateItemFromIDList (pidl, IID_PPV_ARGS (&item))) && item != nullptr)
        {
            item->BindToHandler (nullptr, BHID_DataObject, IID_PPV_ARGS (&data));
            item->Release();
        }
        ILFree (pidl);
    }

    bool ok = false, failed = (data == nullptr);
    if (data != nullptr)
    {
        // a nice drag image when the shell can make one (ignored if not)
        HWND hwnd = source != nullptr ? (HWND) source->getWindowHandle() : nullptr;
        auto* dropSource = new DropSource();
        DWORD effect = DROPEFFECT_NONE;
        const HRESULT hr = (hwnd != nullptr) ? SHDoDragDrop (hwnd, data, dropSource, DROPEFFECT_COPY | DROPEFFECT_LINK, &effect)
                                             : DoDragDrop (data, dropSource, DROPEFFECT_COPY | DROPEFFECT_LINK, &effect);
        ok = (hr == DRAGDROP_S_DROP);
        failed = FAILED (hr);
        dropSource->Release();
        data->Release();
    }

    if (SUCCEEDED (oleInit)) OleUninitialize();

    if (failed)   // the shell could not give us an object, or Windows refused the drag: fall back to JUCE's way
        return juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, source);
    return ok;
}

#else

bool shamanape::dragFileToHost (const juce::File& file, juce::Component* source)
{
    if (! file.existsAsFile()) return false;
    return juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, source);
}

#endif
