#include "cove.hpp"
#include "canvas.hpp"

#include <numbers>

namespace {

constexpr double pi = std::numbers::pi;
constexpr uint32_t brass = 0xDFAF5F, gold = 0xFFE6A1, ivory = 0xFFF7D7, turquoise = 0x65F4D6;

void dot(Canvas &c, double x, double y, double r, uint32_t color, double alpha = 1)
{
    c.color(color, alpha);
    cairo_arc(c.cr, x, y, r, 0, 2 * pi);
    cairo_fill(c.cr);
}

void ring(Canvas &c, double x, double y, double r, uint32_t color, double width = 1, double alpha = 1)
{
    c.color(color, alpha);
    cairo_set_line_width(c.cr, width);
    cairo_arc(c.cr, x, y, r, 0, 2 * pi);
    cairo_stroke(c.cr);
}

void glow(Canvas &c, double x, double y, double r, uint32_t color, double alpha)
{
    auto *light = cairo_pattern_create_radial(x, y, 0, x, y, r);
    for (double offset : {0., 0.3, 1.}) {
        cairo_pattern_add_color_stop_rgba(light, offset, (color >> 16) / 255., ((color >> 8) & 255) / 255.,
                                          (color & 255) / 255., alpha * (1 - offset) * (1 - offset));
    }
    cairo_set_source(c.cr, light);
    cairo_arc(c.cr, x, y, r, 0, 2 * pi);
    cairo_fill(c.cr);
    cairo_pattern_destroy(light);
}

struct Flight {
    double x, y, rx, ry, speed, phase, size;
    uint32_t color, hair;

    double px(double a) const { return x + rx * std::sin(a) + 3 * std::sin(3 * a); }
    double py(double a) const { return y + ry * std::sin(2 * a + phase) + 2.5 * std::cos(a * 5); }
};

void fairy(Canvas &c, const Flight &f, double t)
{
    const double a = t * f.speed + f.phase;
    const double x = f.px(a), y = f.py(a);
    // Chaque étincelle reste au point de passage de la fée, puis retombe.
    for (int i = 0; i < 38; ++i) {
        const double age = std::fmod(t * 0.64 + i / 38., 1.);
        const double past = a - age * f.speed / 0.64;
        const double sx = f.px(past) + age * 5 * std::sin(7.3 * i);
        const double sy = f.py(past) + age * age * 14 + age * 6 * std::cos(5.1 * i);
        const double b = (1 - age) * (0.72 + 0.28 * std::cos(i * 3 + t * 9));
        if (i % 6 == 0) c.star(sx, sy, 1.6 + 2.2 * b, ivory, b);
        else dot(c, sx, sy, 0.5 + b, i % 2 ? f.color : gold, b);
    }
    glow(c, x, y, 29 * f.size, f.color, 0.65);

    auto *cr = c.cr;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    const double direction = std::tanh(3.4 * std::cos(a));
    cairo_rotate(cr, direction * 0.29);
    cairo_scale(cr, f.size, f.size);
    // Deux paires d'ailes articulées à la base du dos.
    for (int side : {-1, 1}) {
        for (int lower : {0, 1}) {
            const double beat = 0.5 + 0.5 * std::sin(t * 23 + f.phase + side * 0.25 - lower * 0.48);
            cairo_save(cr);
            cairo_translate(cr, -direction * 2, -3);
            cairo_scale(cr, side * (0.36 + beat * 0.64) * (1 - side * direction * 0.25), 1);
            cairo_rotate(cr, (lower ? 0.96 : -0.22) + beat * 0.35);
            if (lower) cairo_scale(cr, 0.72, 0.68);
            cairo_move_to(cr, 0, 0);
            cairo_curve_to(cr, 1, -7, 8, -14, 17, -14);
            cairo_curve_to(cr, 17, -4, 10, 0, 0, 0);
            c.color(f.color, 0.64);
            cairo_fill_preserve(cr);
            c.color(ivory, 0.93);
            cairo_set_line_width(cr, 1);
            cairo_stroke(cr);
            c.line(1, -1, 13, -10, 0xFFFFFF, 0.8, 0.82);
            dot(c, 12, -6.5, 1.25, 0xFFFFFF, 0.8);
            cairo_restore(cr);
        }
    }

    // Les jambes se replient dans le sillage, une main porte une étoile.
    const double sway = 1.6 * std::sin(4.5 * t + f.phase);
    c.line(1, 4, 2 - direction * 2, 14 + sway, ivory, 1.5);
    c.line(-1, 4, -4 * direction, 10, gold, 1.6);
    c.line(-4 * direction, 10, -9 * direction - 1, 13 - sway, gold, 1.4);
    c.line(-1, -3, -7, 1 + sway, ivory, 1.4);
    c.line(1, -3, 9, -6 + sway, ivory, 1.45);
    c.star(10, -7 + sway, 3.8, ivory);
    cairo_move_to(cr, -2.7, -5);
    cairo_line_to(cr, 2.7, -5);
    cairo_curve_to(cr, 1, 0, 3, 1, 6, 6);
    cairo_curve_to(cr, 3, 8, -3, 8, -7, 5);
    cairo_curve_to(cr, -3, 2, -1, 0, -2.7, -5);
    c.color(f.color);
    cairo_fill(cr);
    c.line(-1.7, -0.7, 1.8, -0.7, gold, 1.3);
    dot(c, 0, -8, 4.1, f.hair);
    dot(c, direction, -7.3, 3.05, 0xFFE0AF);
    dot(c, -2 * direction, -10, 2.8, f.hair);
    dot(c, -4 * direction, -7.7, 2.1, f.hair);
    c.star(-3, -11.6, 2.7, ivory);
    cairo_restore(cr);
}

void title(Canvas &c)
{
    constexpr auto name = "Dreamlight Remap";
    // Lettrage en relief, avec un reflet doré sur le haut des lettres.
    c.text(258, 76, name, 41, 0x070E28, Serif, Center);
    c.font(41, Serif);
    auto *cr = c.cr;
    cairo_move_to(cr, std::round(258 - c.measure(name) / 2), 87);
    cairo_text_path(cr, name);
    auto *g = cairo_pattern_create_linear(0, 59, 0, 96);
    cairo_pattern_add_color_stop_rgb(g, 0, 1, 1, 0.89);
    cairo_pattern_add_color_stop_rgb(g, 0.54, 1, 0.87, 0.54);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.98, 0.63, 0.27);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    c.text(258, 113, "Disney Dreamlight Valley", 15, 0xACF5E9, Bold, Center);
    for (int d : {-1, 1}) {
        c.line(258 + d * 119, 113, 258 + d * 157, 113, brass, 1, 0.9);
        c.star(258 + d * 112, 113, 5, gold);
    }
}

} // namespace

void drawCove(Canvas &c, double t)
{
    // Reflets de la lune et lueurs irrégulières des lanternes et des hublots.
    for (int i = 0; i < 32; ++i) {
        const double a = i * 7.19 + t * (1.4 + (i % 3) * 0.45);
        const double x = 515 + 33 * std::sin(i * 8.5) + 3 * std::cos(a);
        const double y = 138 + (i * 13) % 25 + std::sin(a);
        c.line(x - 1, y, x + 3 + 2 * std::sin(a), y, gold, 1.1, 0.34 + 0.32 * std::cos(a));
    }
    const double flicker = 0.48 + 0.1 * std::sin(5 * t) + 0.08 * std::cos(8.7 * t);
    glow(c, 33, 75, 35, 0xFFAB32, flicker);
    glow(c, 715, 536, 56, 0xFFAD2C, flicker);
    for (int i = 0; i < 6; ++i)
        glow(c, 590 + i * 13, 124 - i * 1.5, 9, 0xFFBA30, 0.35 + 0.3 * std::sin(4 * t + i));
    for (int i = 0; i < 35; ++i) {
        const double b = 0.5 + 0.5 * std::sin(t * 1.9 + 1.4 * i);
        const bool coin = i < 11;
        const int x = coin ? (29 + 61 * i) % 136 + 22 : (239 * i) % 709 + 10;
        const int y = coin ? 547 + i * 19 % 51 : i * 29 % 49 + 3;
        c.star(x, y, (coin ? 5 : 3) * b + 0.4, coin ? gold : 0xC4F2FF, b * b);
    }
    title(c);
    static constexpr Flight flights[] = {
        {284, 28, 146, 10, 0.62, 0.2, 0.87, 0x64FFE0, 0xE76D70},
        {462, 99, 26, 34, 0.98, 1.7, 0.91, 0xF5A4FF, 0xA576EB},
        {99, 130, 53, 12, 0.83, 3.1, 0.73, 0xFFD577, 0xB65069},
        {627, 575, 34, 12, 0.93, 2.3, 0.91, 0x7CE7FF, 0xA05BEB},
    };
    for (const auto &f : flights) fairy(c, f, t);
}

void drawChart(Canvas &c, int x, int y, int w, int h)
{
    auto *cr = c.cr;
    auto frame = [&](int inset) {
        const double cut = 22 - inset * 0.5;
        const double l = x + inset, r = x + w - inset, top = y + inset, bottom = y + h - inset;
        cairo_move_to(cr, l + cut, top);
        cairo_line_to(cr, r - cut, top);
        cairo_line_to(cr, r, top + cut);
        cairo_line_to(cr, r, bottom - cut);
        cairo_line_to(cr, r - cut, bottom);
        cairo_line_to(cr, l + cut, bottom);
        cairo_line_to(cr, l, bottom - cut);
        cairo_line_to(cr, l, top + cut);
        cairo_close_path(cr);
    };
    cairo_save(cr);
    frame(0);
    cairo_clip(cr);
    c.gradient(x, y, w, h, 0, 0x103748, 0x08172C, 0.962);
    glow(c, x + w / 2, y + h / 3, 295, 0x168D9B, 0.17);

    // Lignes de rhumb et contours d'une carte marine gravée dans le fond.
    for (int d : {-1, 1}) {
        const int center = x + w / 2 + d * 310;
        for (int r : {82, 90, 137, 183})
            ring(c, center, 356, r, 0x7CE6D8, 0.8, 0.086);
        for (int n = -7; n <= 7; ++n) {
            const double a = n * pi / 16;
            c.line(center, 356, center - d * 255 * std::cos(a), 356 + 255 * std::sin(a), 0x9CCAC5, 0.75, 0.085);
        }
    }
    cairo_restore(cr);
    for (int inset : {0, 2, 6}) {
        frame(inset);
        c.color(inset == 2 ? 0xFFDE89 : 0xC89545, inset == 6 ? 0.66 : 1.);
        cairo_set_line_width(cr, inset == 0 ? 2 : 1);
        cairo_stroke(cr);
    }
    for (int dx : {1, -1}) {
        for (int dy : {1, -1}) {
            cairo_save(cr);
            cairo_translate(cr, dx == 1 ? x : x + w, dy == 1 ? y : y + h);
            cairo_scale(cr, dx, dy);
            c.line(12, 49, 12, 25, brass, 1.3);
            c.line(12, 25, 25, 12, brass, 1.3);
            c.line(25, 12, 49, 12, brass, 1.3);
            c.star(19, 19, 7, gold);
            dot(c, 12, 51, 1.6, gold);
            dot(c, 51, 12, 1.6, gold);
            cairo_restore(cr);
        }
    }

    // Ancre et filet sous le titre.
    ring(c, 89, 185, 3.5, gold, 1.8);
    c.line(89, 189, 89, 207, gold, 2.2);
    c.line(82, 192, 96, 192, gold, 2);
    for (int d : {-1, 1}) {
        cairo_move_to(cr, 89, 206);
        cairo_curve_to(cr, 89 + 6 * d, 203, 89 + 10 * d, 203, 89 + 11 * d, 197);
        c.color(gold);
        cairo_set_line_width(cr, 2);
        cairo_stroke(cr);
        c.line(89 + 11 * d, 197, 89 + 7 * d, 199, gold, 1.8);
        c.line(89 + 11 * d, 197, 89 + 13 * d, 201, gold, 1.8);
        c.line(380 + 22 * d, 221.5, 380 + d * 304, 221.5, brass, 1, 0.63);
        c.star(380 + 13 * d, 221.5, 3.8, brass);
    }
    c.star(380, 221.5, 8, turquoise);
}

void drawCompass(Canvas &c, int x, int y, double t)
{
    auto *cr = c.cr;
    cairo_save(cr);
    cairo_translate(cr, x, y + 3 + std::sin(t * 1.8) * 1.7);
    glow(c, 0, 0, 82, 0x34E5CF, 0.34);
    ring(c, 0, -42, 6.5, brass, 3);
    dot(c, 0, 3, 41, 0x05121C, 0.65);
    c.gradient(-40, -40, 80, 80, 40, 0xFFF0AB, 0x9E5E20);
    ring(c, 0, 0, 40, 0xFFE9A7, 1.3);
    c.gradient(-35, -35, 70, 70, 35, 0x1C5367, 0x071429);
    ring(c, 0, 0, 35, 0x955A20, 1.6);
    ring(c, 0, 0, 25, 0x76E5CD, 1, 0.56);
    for (int i = 0; i < 48; ++i) {
        const bool major = i % 6 == 0;
        c.line(0, -32, 0, major ? -26 : -30, major ? gold : brass, major ? 2 : 1);
        if (major) {
            cairo_move_to(cr, 0, -24);
            cairo_line_to(cr, 5, 0);
            cairo_line_to(cr, -5, 0);
            cairo_close_path(cr);
            c.color(i % 12 ? 0x488D93 : 0x78CCC0);
            cairo_fill(cr);
        }
        cairo_rotate(cr, pi / 24);
    }
    // Aiguille suspendue avec une oscillation plus rapide et de faible amplitude.
    cairo_save(cr);
    cairo_rotate(cr, 0.55 + 0.68 * std::sin(t * 1.2) + 0.13 * std::sin(t * 3.6));
    for (int i = 0; i < 2; ++i) {
        for (int d : {-1, 1}) {
            cairo_move_to(cr, 0, -29);
            cairo_line_to(cr, 7 * d, 0);
            cairo_line_to(cr, 0, 3);
            cairo_close_path(cr);
            c.color(i == 0 ? (d == 1 ? 0xFF8264 : 0xC33842) : (d == 1 ? gold : ivory));
            cairo_fill(cr);
        }
        cairo_rotate(cr, pi);
    }
    dot(c, 0, 0, 5, brass);
    dot(c, 0, 0, 3.4, gold);
    dot(c, 0, 0, 2.1, 0x008F91);
    cairo_restore(cr);
    for (int d : {-1, 1}) {
        c.star(d * 56, d * 12, 7 + 2 * std::sin(t * 3 + d), gold);
        c.star(d * 69, -d * 4, 4, turquoise);
        c.star(d * 46, -d * 24, 4.5, ivory);
    }
    cairo_restore(cr);
}
