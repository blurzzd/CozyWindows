#pragma once
#include "Core.h"
struct Graphics {
    ComPtr<ID3D11Device> gpu;
    ComPtr<ID2D1Factory1> factory;
    ComPtr<ID2D1Device> device;
    ComPtr<IDXGIFactory2> dxgi;
    ComPtr<IDCompositionDevice> compositor;
    ComPtr<IDWriteFactory> write;
    ComPtr<IWICImagingFactory> wic;
    map<tuple<int, int, int>, ComPtr<IDWriteTextFormat>> formats;
    void init() {
        check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.ReleaseAndGetAddressOf()));
        check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                  reinterpret_cast<IUnknown**>(write.ReleaseAndGetAddressOf())));
        check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)));
        for (auto type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP})
            if (SUCCEEDED(D3D11CreateDevice(nullptr, type, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr,
                                            0, D3D11_SDK_VERSION, &gpu, nullptr, nullptr)))
                break;
        ComPtr<IDXGIDevice> dx;
        check(gpu.As(&dx));
        check(factory->CreateDevice(dx.Get(), &device));
        ComPtr<IDXGIAdapter> adapter;
        check(dx->GetAdapter(&adapter));
        check(adapter->GetParent(IID_PPV_ARGS(&dxgi)));
        check(DCompositionCreateDevice(dx.Get(), IID_PPV_ARGS(&compositor)));
    }
    IDWriteTextFormat* font(float size, int face, int weight) {
        auto& f = formats[{int(size * 10), face, weight}];
        if (!f) {
            check(write->CreateTextFormat(face == 1   ? L"Georgia"
                                          : face == 2 ? L"Segoe MDL2 Assets"
                                                      : L"Segoe UI",
                                          nullptr, DWRITE_FONT_WEIGHT(weight), DWRITE_FONT_STYLE_NORMAL,
                                          DWRITE_FONT_STRETCH_NORMAL, size, L"en-US", &f));
            f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        return f.Get();
    }
} gfx;
D2D1_COLOR_F color(int c, float a = 1) {
    return D2D1::ColorF(UINT32(c), unit(a));
}
struct Canvas {
    ComPtr<ID2D1RenderTarget> rt;
    ComPtr<ID2D1SolidColorBrush> solid;
    map<int, ComPtr<ID2D1Bitmap>> images;
    map<pair<int, int>, ComPtr<ID2D1LinearGradientBrush>> gradients;
    map<int, ComPtr<ID2D1RadialGradientBrush>> halos;
    void bind(ID2D1RenderTarget* t) {
        rt = t;
        images.clear();
        gradients.clear();
        halos.clear();
        check(rt->CreateSolidColorBrush(color(0), solid.ReleaseAndGetAddressOf()));
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    auto brush(int c, float a = 1) {
        solid->SetColor(color(c, a));
        return solid.Get();
    }
    Mat matrix() {
        Mat m;
        rt->GetTransform(&m);
        return m;
    }
    void transform(Mat m) { rt->SetTransform(m); }
    void clip(R r) { rt->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_ALIASED); }
    void pop() { rt->PopAxisAlignedClip(); }
    void rect(R r, int c, float a = 1, float rad = 0) {
        if (rad)
            rt->FillRoundedRectangle({r, rad, rad}, brush(c, a));
        else
            rt->FillRectangle(r, brush(c, a));
    }
    void border(R r, int c, float a = 1, float rad = 0, float w = 1) {
        rt->DrawRoundedRectangle({r, rad, rad}, brush(c, a), w);
    }
    void line(float x, float y, float u, float v, int c, float w = 1, float a = 1) {
        rt->DrawLine({x, y}, {u, v}, brush(c, a), w);
    }
    void dot(float x, float y, float w, float h, int c, float a = 1) {
        rt->FillEllipse({{x, y}, w, h}, brush(c, a));
    }
    void circle(float x, float y, float r, int c, float a = 1) { dot(x, y, r, r, c, a); }
    void ring(float x, float y, float r, int c, float w, float a = 1) {
        rt->DrawEllipse({{x, y}, r, r}, brush(c, a), w);
    }
    ID2D1LinearGradientBrush* grad(R r, int c, int d, float alpha = 1) {
        auto& b = gradients[{c, d}];
        if (!b) {
            D2D1_GRADIENT_STOP stops[] = {{0, color(c)}, {1, color(d)}};
            ComPtr<ID2D1GradientStopCollection> s;
            check(rt->CreateGradientStopCollection(stops, 2, &s));
            check(rt->CreateLinearGradientBrush({{0, 0}, {0, 1}}, s.Get(), &b));
        }
        b->SetStartPoint({r.left, r.top});
        b->SetEndPoint({r.left, r.bottom});
        b->SetOpacity(alpha);
        return b.Get();
    }
    void wash(R r, int c, int d, float a = 1, float rad = 0) {
        rt->FillRoundedRectangle({r, rad, rad}, grad(r, c, d, a));
    }
    void glow(float x, float y, float rx, float ry, int c, float a) {
        auto& b = halos[c];
        if (!b) {
            D2D1_GRADIENT_STOP stops[] = {{0, color(c)}, {.36f, color(c, .46f)}, {1, color(c, 0)}};
            ComPtr<ID2D1GradientStopCollection> s;
            check(rt->CreateGradientStopCollection(stops, 3, &s));
            check(rt->CreateRadialGradientBrush({{0, 0}, {0, 0}, 1, 1}, s.Get(), &b));
        }
        b->SetCenter({x, y});
        b->SetRadiusX(rx);
        b->SetRadiusY(ry);
        b->SetOpacity(unit(a));
        rt->FillEllipse({{x, y}, rx, ry}, b.Get());
    }
    void path(const P* pts, size_t n, ID2D1Brush* b) {
        if (n < 3)
            return;
        ComPtr<ID2D1PathGeometry> g;
        check(gfx.factory->CreatePathGeometry(&g));
        ComPtr<ID2D1GeometrySink> s;
        check(g->Open(&s));
        s->BeginFigure(*pts, D2D1_FIGURE_BEGIN_FILLED);
        s->AddLines(pts + 1, UINT32(n - 1));
        s->EndFigure(D2D1_FIGURE_END_CLOSED);
        s->Close();
        rt->FillGeometry(g.Get(), b);
    }
    void poly(initializer_list<P> pts, int c, float a = 1) { path(pts.begin(), pts.size(), brush(c, a)); }
    void star(float x, float y, float r, int c, float a = 1, int arms = 4) {
        P pts[12];
        for (int i = 0; i < arms * 2; i++) {
            float t = i * pi / arms, q = i % 2 ? r * .35f : r;
            pts[i] = {x + q * sinf(t), y - q * cosf(t)};
        }
        path(pts, arms * 2, brush(c, a));
    }
    void text(wstring_view s, R r, float size, int c, int weight = 400, int face = 0, int align = 0,
              float a = 1, bool wrap = false) {
        auto f = gfx.font(size, face, weight);
        f->SetTextAlignment(align == 1   ? DWRITE_TEXT_ALIGNMENT_CENTER
                            : align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING
                                         : DWRITE_TEXT_ALIGNMENT_LEADING);
        f->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        rt->DrawText(s.data(), (UINT32)s.size(), f, r, brush(c, a), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void icon(int glyph, R r, float sz, int c) {
        // Winter symbols use a 16 DIP grid to keep them crisp at tray sizes.
        if (glyph < 0x10000) {
            wchar_t ch = wchar_t(glyph);
            text({&ch, 1}, r, sz, c, 400, 2, 1);
            return;
        }
        auto m = matrix();
        transform(Mat::Scale(sz / 16, sz / 16) *
                  Mat::Translation((r.left + r.right) / 2, (r.top + r.bottom) / 2) * m);
        switch (glyph) {
        case 0x10000:
            for (int j = 0; j < 6; j++) {
                float a = j * pi / 3, x = sinf(a), y = cosf(a);
                line(0, 0, x * 8, y * 8, c, 1.3f);
                for (int d : {-1, 1})
                    line(x * 4, y * 4, x * 6 + y * 2 * d, y * 6 - x * 2 * d, c, 1.1f);
            }
            break;
        case 0x10001:
            border({-6, -1, 6, 7}, c, 1, 1, 1.35f);
            border({-7, -3, 7, 0}, c, 1, 1, 1.3f);
            line(0, -3, 0, 7, c, 1.35f);
            ring(-2, -5, 2, c, 1.2f);
            ring(2, -5, 2, c, 1.2f);
            break;
        case 0x10002:
            poly({{0, -8}, {-5, -2}, {-2, -2}, {-7, 4}, {7, 4}, {2, -2}, {5, -2}}, c);
            rect({-1, 4, 1, 7}, c);
            break;
        case 0x10003:
            poly({{-2, -8},
                  {2, -5},
                  {4, 0},
                  {6, -3},
                  {6, 3},
                  {4, 6},
                  {0, 8},
                  {-4, 6},
                  {-6, 3},
                  {-5, -3},
                  {-3, 0}},
                 c);
            poly({{0, -1}, {3, 5}, {0, 7}, {-2, 5}}, 0x733726);
            break;
        case 0x10004:
            circle(0, 3, 4.4f, c);
            circle(0, -4, 3, c);
            line(-4, 1, -7, -2, c, 1.3f);
            line(4, 1, 7, -2, c, 1.3f);
            line(-4, -6, 4, -6, c, 1.5f);
            rect({-2, -9, 2, -6}, c);
            line(-3, -1, 3, -1, 0x79333a, 1.5f);
            break;
        case 0x10005:
            for (int i = -1; i <= 1; i++)
                poly({{i * 5.f - 2, -6}, {i * 5.f + 2, -6}, {i * 5.f, i == 0 ? 8.f : 4.f}}, c);
            break;
        case 0x10006:
            for (int i = -1; i <= 1; i++)
                line(-7, i * 4.f, i ? 3.f : 6.f, i * 4.f, c, 1.4f);
            ring(3, -5.7f, 1.7f, c, 1.2f);
            ring(3, 5.7f, 1.7f, c, 1.2f);
            break;
        case 0x10007:
            for (int i = 0; i < 4; i++)
                circle(-6 + 4.f * i, (i == 0 || i == 3) ? -1.f : -5.f, 1.9f, c);
            dot(0, 3, 4.8f, 3.8f, c);
            break;
        }
        transform(m);
    }
    ID2D1Bitmap* bitmap(int id) {
        auto& b = images[id];
        if (b)
            return b.Get();
        auto bytes = Assets::data(id);
        ComPtr<IWICStream> stream;
        check(gfx.wic->CreateStream(&stream));
        check(stream->InitializeFromMemory((BYTE*)bytes.data(), DWORD(bytes.size())));
        ComPtr<IWICBitmapDecoder> decoder;
        check(
            gfx.wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder));
        ComPtr<IWICBitmapFrameDecode> frame;
        check(decoder->GetFrame(0, &frame));
        ComPtr<IWICFormatConverter> convert;
        check(gfx.wic->CreateFormatConverter(&convert));
        check(convert->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone,
                                  nullptr, 0, WICBitmapPaletteTypeCustom));
        check(rt->CreateBitmapFromWicBitmap(convert.Get(), &b));
        return b.Get();
    }
    void image(int id, R r, float alpha = 1, bool crop = true, float rad = 0) {
        auto img = bitmap(id);
        auto s = img->GetSize();
        float w = s.width, h = s.height;
        if (crop) {
            float aspect = (r.right - r.left) / (r.bottom - r.top);
            w = min(w, h * aspect);
            h = min(h, w / aspect);
        }
        ComPtr<ID2D1RoundedRectangleGeometry> mask;
        ComPtr<ID2D1Layer> layer;
        if (rad) {
            check(gfx.factory->CreateRoundedRectangleGeometry({r, rad, rad}, &mask));
            check(rt->CreateLayer(&layer));
            rt->PushLayer(D2D1::LayerParameters(r, mask.Get()), layer.Get());
        }
        rt->DrawBitmap(img, r, alpha, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                       box((s.width - w) / 2, (s.height - h) / 2, w, h));
        if (rad)
            rt->PopLayer();
    }
};
struct Surface : Canvas {
    ComPtr<IDXGISwapChain1> chain;
    ComPtr<IDCompositionTarget> target;
    ComPtr<IDCompositionVisual> visual;
    ComPtr<ID2D1DeviceContext> context;
    void create(HWND hwnd, int width, int height, float dpi) {
        DXGI_SWAP_CHAIN_DESC1 d{};
        d.Width = width;
        d.Height = height;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount = 2;
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        check(gfx.dxgi->CreateSwapChainForComposition(gfx.gpu.Get(), &d, nullptr, &chain));
        check(gfx.compositor->CreateTargetForHwnd(hwnd, TRUE, &target));
        check(gfx.compositor->CreateVisual(&visual));
        check(visual->SetContent(chain.Get()));
        check(target->SetRoot(visual.Get()));
        check(gfx.compositor->Commit());
        check(gfx.device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &context));
        ComPtr<IDXGISurface> buffer;
        check(chain->GetBuffer(0, IID_PPV_ARGS(&buffer)));
        ComPtr<ID2D1Bitmap1> bmp;
        auto props =
            D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                                    D2D1::PixelFormat(d.Format, D2D1_ALPHA_MODE_PREMULTIPLIED), dpi, dpi);
        check(context->CreateBitmapFromDxgiSurface(buffer.Get(), &props, &bmp));
        context->SetTarget(bmp.Get());
        context->SetDpi(dpi, dpi);
        bind(context.Get());
    }
    void begin() {
        rt->BeginDraw();
        rt->Clear(color(0, 0));
    }
    void present() {
        check(rt->EndDraw());
        check(chain->Present(0, 0));
    }
};
