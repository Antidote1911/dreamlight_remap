#pragma once

#include <cairo/cairo.h>
#ifdef _WIN32
#include <cairo/cairo-win32.h>
#endif
#include <cstring>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

inline uint32_t mix(uint32_t a, uint32_t b, float t)
{
    t = std::clamp(t, 0.f, 1.f);
    auto ch = [&](int s) {
        float x = static_cast<float>((a >> s) & 0xFF), y = static_cast<float>((b >> s) & 0xFF);
        return static_cast<uint32_t>(x + (y - x) * t + 0.5f) << s;
    };
    return ch(16) | ch(8) | ch(0);
}

// Décode un caractère UTF-8 ; avance `i`.
inline uint32_t nextCodepoint(const std::string& s, size_t& i)
{
    unsigned char c = static_cast<unsigned char>(s[i++]);
    if (c < 0x80) return c;
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    uint32_t cp = c & (0x3F >> extra);
    while (extra-- > 0 && i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80)
        cp = (cp << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
    return cp;
}

inline void appendUtf8(std::string& out, uint32_t cp)
{
    if (cp < 0x80) out += static_cast<char>(cp);
    else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

inline size_t codepointCount(const std::string& s)
{
    size_t n = 0;
    for (size_t i = 0; i < s.size(); ++n) nextCodepoint(s, i);
    return n;
}

// Retire le dernier caractère (UTF-8).
inline void popCodepoint(std::string& s)
{
    while (!s.empty()) {
        const unsigned char c = static_cast<unsigned char>(s.back());
        s.pop_back();
        if ((c & 0xC0) != 0x80) break;
    }
}

enum Face { Regular, Bold, Serif, Italic, Title };
enum Align { Left, Center, Right };

// Le tampon de la fenêtre et la surface Cairo utilisent le même format 0x00RRGGBB.
struct Canvas {
    int w = 0, h = 0;
    std::vector<uint32_t> px;
    cairo_t *cr = nullptr;
#ifdef _WIN32
    cairo_font_face_t *fonts[Title + 1]{};
#endif
    struct DestroySurface {
        void operator()(cairo_surface_t *surface) const { cairo_surface_destroy(surface); }
    };
    using Background = std::unique_ptr<cairo_surface_t, DestroySurface>;

    Canvas() = default;
    Canvas(const Canvas &) = delete;
    Canvas &operator=(const Canvas &) = delete;
    ~Canvas()
    {
        if (cr) cairo_destroy(cr);
#ifdef _WIN32
        for (auto *font : fonts) if (font) cairo_font_face_destroy(font);
#endif
    }

    void init(int width, int height)
    {
        w = width;
        h = height;
        px.resize(w * h);
        auto *surface = cairo_image_surface_create_for_data(reinterpret_cast<unsigned char *>(px.data()),
                                                            CAIRO_FORMAT_RGB24, w, h, w * 4);
        cr = cairo_create(surface);
        cairo_surface_destroy(surface);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    }

    // Un seul décodage par décor, y compris pour les miniatures du sélecteur.
    Background loadBackground(const uint8_t *png, const uint8_t *end, int extraHeight = 0)
    {
        struct Stream { const uint8_t *data, *end; } stream{png, end};
        auto read = [](void *ptr, unsigned char *out, unsigned len) {
            auto &s = *static_cast<Stream *>(ptr);
            if (size_t(s.end - s.data) < len) return CAIRO_STATUS_READ_ERROR;
            std::memcpy(out, s.data, len);
            s.data += len;
            return CAIRO_STATUS_SUCCESS;
        };
        auto *image = cairo_image_surface_create_from_png_stream(read, &stream);
        Background background(cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h));
        auto *bg = cairo_create(background.get());
        if (cairo_surface_status(image) == CAIRO_STATUS_SUCCESS) {
            cairo_scale(bg, double(w) / cairo_image_surface_get_width(image), double(h + extraHeight) / cairo_image_surface_get_height(image));
            cairo_set_source_surface(bg, image, 0, 0);
            cairo_pattern_set_filter(cairo_get_source(bg), CAIRO_FILTER_BEST);
            cairo_pattern_set_extend(cairo_get_source(bg), CAIRO_EXTEND_PAD);
        } else {
            cairo_set_source_rgb(bg, 1, 0.79, 0.86);
        }
        cairo_paint(bg);
        cairo_destroy(bg);
        cairo_surface_destroy(image);
        return background;
    }

    void begin(const Background &background)
    {
        cairo_set_source_surface(cr, background.get(), 0, 0);
        cairo_paint(cr);
    }
    void color(uint32_t c, double a = 1)
    {
        cairo_set_source_rgba(cr, (c >> 16) / 255., ((c >> 8) & 255) / 255., (c & 255) / 255., a);
    }
    void path(double x, double y, double width, double height, double r)
    {
        constexpr double pi = 3.141592653589793;
        r = std::min({r, width / 2, height / 2});
        cairo_new_sub_path(cr);
        cairo_arc(cr, x + width - r, y + r, r, -pi / 2, 0);
        cairo_arc(cr, x + width - r, y + height - r, r, 0, pi / 2);
        cairo_arc(cr, x + r, y + height - r, r, pi / 2, pi);
        cairo_arc(cr, x + r, y + r, r, pi, 1.5 * pi);
        cairo_close_path(cr);
    }
    void box(double x, double y, double width, double height, double r, uint32_t c, double a = 1)
    {
        path(x, y, width, height, r);
        color(c, a);
        cairo_fill(cr);
    }
    void outline(double x, double y, double width, double height, double r, uint32_t c, double a = 1, double stroke = 1)
    {
        path(x, y, width, height, r);
        color(c, a);
        cairo_set_line_width(cr, stroke);
        cairo_stroke(cr);
    }
    void gradient(double x, double y, double width, double height, double r, uint32_t top, uint32_t bottom, double a = 1)
    {
        auto *fill = cairo_pattern_create_linear(0, y, 0, y + height);
        auto stop = [&](double offset, uint32_t c) {
            cairo_pattern_add_color_stop_rgba(fill, offset, (c >> 16) / 255., ((c >> 8) & 255) / 255., (c & 255) / 255., a);
        };
        stop(0, top);
        stop(1, bottom);
        path(x, y, width, height, r);
        cairo_set_source(cr, fill);
        cairo_fill(cr);
        cairo_pattern_destroy(fill);
    }
    void line(double x, double y, double x2, double y2, uint32_t c, double stroke = 1, double a = 1)
    {
        cairo_move_to(cr, x, y);
        cairo_line_to(cr, x2, y2);
        color(c, a);
        cairo_set_line_width(cr, stroke);
        cairo_stroke(cr);
    }
    void star(double x, double y, double size, uint32_t c, double a = 1)
    {
        cairo_save(cr);
        cairo_translate(cr, x, y);
        cairo_scale(cr, size * 0.78, size);
        cairo_move_to(cr, 0, -1);
        for (int i = 0; i < 4; ++i) {
            cairo_curve_to(cr, 0.12, -0.3, 0.3, -0.12, 1, 0);
            cairo_rotate(cr, 1.57079632679);
        }
        color(c, a);
        cairo_fill(cr);
        cairo_restore(cr);
    }
    void font(double size, Face face)
    {
        const bool serif = face == Title || face == Italic || face == Serif;
        const bool italic = face == Title || face == Italic;
        const bool bold = face == Title || face == Serif || face == Bold;
#ifdef _WIN32
        // Charger les polices de Windows sans dépendre de la configuration de Fontconfig de MSYS2.
        if (!fonts[face]) {
            LOGFONTW spec{};
            spec.lfCharSet = DEFAULT_CHARSET;
            spec.lfWeight = bold ? FW_BOLD : FW_NORMAL;
            spec.lfItalic = italic;
            spec.lfOutPrecision = OUT_TT_ONLY_PRECIS;
            lstrcpynW(spec.lfFaceName, serif ? L"Times New Roman" : L"Arial", LF_FACESIZE);
            fonts[face] = cairo_win32_font_face_create_for_logfontw(&spec);
        }
        cairo_set_font_face(cr, fonts[face]);
#else
        cairo_select_font_face(cr, serif ? "Liberation Serif" : "sans-serif",
                               italic ? CAIRO_FONT_SLANT_ITALIC : CAIRO_FONT_SLANT_NORMAL,
                               bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
#endif
        cairo_set_font_size(cr, size);
    }
    double measure(const std::string &s)
    {
        cairo_text_extents_t ext;
        cairo_text_extents(cr, s.c_str(), &ext);
        return ext.x_advance;
    }
    // Position verticale au centre de la ligne, indépendamment des accents.
    double text(double x, double y, const std::string &s, double size, uint32_t c, Face face = Regular,
                Align align = Left, int maxWidth = 0)
    {
        font(size, face);
        std::string shown = s;
        if (maxWidth && measure(shown) > maxWidth) {
            const double remaining = maxWidth - measure("…");
            while (!shown.empty() && measure(shown) > remaining) popCodepoint(shown);
            shown += "…";
        }
        const double width = measure(shown);
        if (align == Center) x -= width / 2;
        if (align == Right) x -= width;
        cairo_text_extents_t caps;
        cairo_text_extents(cr, "H", &caps);
        cairo_move_to(cr, std::round(x), std::round(y + caps.height / 2));
        color(c);
        cairo_show_text(cr, shown.c_str());
        return width;
    }
};
