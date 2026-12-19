#pragma once
#include "TrayUI.h"
#include <oleacc.h>
#pragma comment(lib, "oleacc.lib")

// MSAA simple children share the exact same labels and layout as keyboard navigation.
// Resolve the model from the HWND on each call so late client calls after close are safe.
constexpr UINT AccessibleAction = WM_APP + 28;
struct PanelAccessibility final : IAccessible {
    HWND h;
    atomic<ULONG> refs{1};
    TrayUI* panel;
    PanelAccessibility(HWND h, TrayUI* value) : h(h), panel(value) {}
    bool valid() const { return IsWindow(h) && GetProp(h, L"Cozy.Panel") == panel; }
    Item* item(VARIANT child) {
        if (!valid() || child.vt != VT_I4 || child.lVal < 1 || size_t(child.lVal) > panel->items.size())
            return nullptr;
        return &panel->items[child.lVal - 1];
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (id != IID_IUnknown && id != IID_IDispatch && id != IID_IAccessible)
            return E_NOINTERFACE;
        *out = static_cast<IAccessible*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG v = --refs;
        if (!v)
            delete this;
        return v;
    }
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* n) override {
        *n = 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT, LCID, ITypeInfo**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID, LPOLESTR*, UINT, LCID, DISPID*) override {
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE Invoke(DISPID, REFIID, LCID, WORD, DISPPARAMS*, VARIANT*, EXCEPINFO*,
                                     UINT*) override {
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE get_accParent(IDispatch** parent) override {
        return AccessibleObjectFromWindow(h, OBJID_WINDOW, IID_IDispatch, (void**)parent);
    }
    HRESULT STDMETHODCALLTYPE get_accChildCount(long* count) override {
        *count = valid() ? long(panel->items.size()) : 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accChild(VARIANT, IDispatch** out) override {
        *out = nullptr;
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accName(VARIANT child, BSTR* out) override {
        if (auto it = item(child))
            *out = SysAllocString(it->name.c_str());
        else if (child.vt == VT_I4 && !child.lVal)
            *out = SysAllocString(L"CozyWindows");
        else
            return E_INVALIDARG;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accRole(VARIANT child, VARIANT* out) override {
        auto it = item(child);
        out->vt = VT_I4;
        out->lVal = it ? (it->value ? ROLE_SYSTEM_SLIDER : ROLE_SYSTEM_PUSHBUTTON) : ROLE_SYSTEM_CLIENT;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accState(VARIANT child, VARIANT* out) override {
        auto it = item(child);
        out->vt = VT_I4;
        out->lVal = STATE_SYSTEM_FOCUSABLE;
        if (it && it->id == panel->keyboard)
            out->lVal |= STATE_SYSTEM_FOCUSED;
        if (!IsWindowVisible(h))
            out->lVal |= STATE_SYSTEM_INVISIBLE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accValue(VARIANT child, BSTR* out) override {
        if (auto it = item(child); it && it->value) {
            *out = SysAllocString(to_wstring(*it->value).c_str());
            return S_OK;
        }
        *out = nullptr;
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accDescription(VARIANT, BSTR* out) override {
        *out = nullptr;
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accHelp(VARIANT, BSTR* out) override {
        *out = nullptr;
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accHelpTopic(BSTR*, VARIANT, long*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE get_accKeyboardShortcut(VARIANT, BSTR* out) override {
        *out = nullptr;
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accFocus(VARIANT* out) override {
        VariantInit(out);
        if (!valid())
            return S_FALSE;
        for (int i = 0; i < int(panel->items.size()); i++)
            if (panel->items[i].id == panel->keyboard) {
                out->vt = VT_I4;
                out->lVal = i + 1;
                return S_OK;
            }
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accSelection(VARIANT* out) override {
        VariantInit(out);
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE get_accDefaultAction(VARIANT child, BSTR* out) override {
        auto it = item(child);
        if (!it || it->value)
            return S_FALSE;
        *out = SysAllocString(L"Press");
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE accSelect(long flags, VARIANT child) override {
        if (auto it = item(child); it && (flags & SELFLAG_TAKEFOCUS)) {
            panel->keyboard = it->id;
            panel->redraw();
            return S_OK;
        }
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE accLocation(long* x, long* y, long* w, long* height, VARIANT child) override {
        RECT r{};
        if (!GetWindowRect(h, &r))
            return S_FALSE;
        if (auto it = item(child)) {
            float k = panel->scale;
            *x = r.left + long(it->r.left * k);
            *y = r.top + long(it->r.top * k);
            *w = long((it->r.right - it->r.left) * k);
            *height = long((it->r.bottom - it->r.top) * k);
        } else {
            *x = r.left;
            *y = r.top;
            *w = r.right - r.left;
            *height = r.bottom - r.top;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE accNavigate(long, VARIANT, VARIANT* out) override {
        VariantInit(out);
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE accHitTest(long x, long y, VARIANT* out) override {
        VariantInit(out);
        if (!valid())
            return S_FALSE;
        POINT pt{x, y};
        ScreenToClient(h, &pt);
        out->vt = VT_I4;
        out->lVal = 0;
        for (int i = 0; i < int(panel->items.size()); i++)
            if (inside(panel->items[i].r, {pt.x / panel->scale, pt.y / panel->scale})) {
                out->lVal = i + 1;
                break;
            }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE accDoDefaultAction(VARIANT child) override {
        if (auto it = item(child); it && IsWindowVisible(h)) {
            PostMessage(h, AccessibleAction, it->id, 0);
            return S_OK;
        }
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE put_accName(VARIANT, BSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE put_accValue(VARIANT child, BSTR value) override {
        if (auto it = item(child); it && it->value && value) {
            *it->value = clamp(_wtoi(value), it->lo, it->hi);
            PostMessage(h, AccessibleAction, it->id, 0);
            return S_OK;
        }
        return E_INVALIDARG;
    }
};
