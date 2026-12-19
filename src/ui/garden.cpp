#include "garden.hpp"
#include "canvas.hpp"

#include <numbers>

namespace {

constexpr double pi = std::numbers::pi;
constexpr uint32_t gold = 0xFFE599, outline = 0x492F59;

void ellipse(Canvas &c, double x, double y, double rx, double ry, uint32_t color, double alpha = 1)
{
    cairo_save(c.cr);
    cairo_translate(c.cr, x, y);
    cairo_scale(c.cr, rx, ry);
    cairo_arc(c.cr, 0, 0, 1, 0, 2 * pi);
    c.color(color, alpha);
    cairo_fill(c.cr);
    cairo_restore(c.cr);
}

void paint(Canvas &c, uint32_t fill, uint32_t rim, double width = 1)
{
    c.color(fill);
    cairo_fill_preserve(c.cr);
    c.color(rim);
    cairo_set_line_width(c.cr, width);
    cairo_stroke(c.cr);
}

void butterfly(Canvas &c, double x, double y, double scale, double angle, double phase, uint32_t upper, uint32_t lower)
{
    auto *cr = c.cr;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);
    cairo_scale(cr, scale, scale);
    for (int d : {-1, 1}) {
        // Les ailes pivotent autour du thorax. Le bord avant remonte en se refermant.
        const double open = 0.5 + 0.5 * std::sin(phase + d * 0.14);
        cairo_save(cr);
        cairo_scale(cr, d * (0.22 + 0.78 * open), 1);
        cairo_rotate(cr, 0.38 * (open - 1));
        cairo_move_to(cr, 0, 1);
        cairo_curve_to(cr, 4, -2, 15, -1, 12, 7);
        cairo_curve_to(cr, 10, 14, 3, 10, 0, 1);
        paint(c, lower, outline, 1.25);
        ellipse(c, 8, 6, 1.8, 1.8, gold);
        cairo_move_to(cr, 0, 2);
        cairo_curve_to(cr, 0, -6, 10, -15, 17, -13);
        cairo_curve_to(cr, 19, -4, 12, 4, 0, 2);
        paint(c, upper, outline, 1.25);
        cairo_move_to(cr, 1, 1);
        cairo_curve_to(cr, 6, -2, 6, -7, 14, -10);
        cairo_curve_to(cr, 13, -4, 7, 0, 1, 1);
        c.color(0xFFFFFF, 0.48);
        cairo_fill(cr);
        ellipse(c, 14, -6, 1.15, 1.15, 0xFFFFFF);
        ellipse(c, 12, -3, 0.9, 0.9, 0xFFFFFF);
        cairo_restore(cr);
        cairo_move_to(cr, 0, -3);
        cairo_curve_to(cr, 0, -7, 4 * d, -8, 4 * d, -9);
        c.color(outline);
        cairo_set_line_width(cr, 0.9);
        cairo_stroke(cr);
    }
    ellipse(c, 0, 1, 1.45, 6, outline);
    ellipse(c, 0, -4, 2, 2, outline);
    cairo_restore(cr);
}

void kitten(Canvas &c, double t, bool right)
{
    auto *cr = c.cr;
    const uint32_t fur = right ? 0x62558F : 0xFFF0D5;
    const uint32_t shade = right ? 0x453A6D : 0xDCAC92;
    const uint32_t bib = right ? 0xDDD9FF : 0xFFFAEE;
    const uint32_t ribbon = right ? 0x49E0D0 : 0xF65C8D;
    const uint32_t rim = right ? 0xAEACF8 : 0x7F5059;
    // À chaque extrémité de la promenade, le chat s'arrête pour regarder en l'air.
    const double cycle = std::fmod(t * (right ? 0.82 : 1.) + (right ? 3.2 : 1.7), 12.);
    const bool back = cycle >= 6;
    const double half = std::fmod(cycle, 6.);
    const double progress = std::min(1., half / 3.6);
    // Au demi-tour le museau passe de l'autre côté du corps et la queue
    // se replie derrière le dos. Les pattes restent au sol.
    const double direction = (back ? -1 : 1) * std::cos(pi * std::clamp((half - 5.2) / 0.75, 0., 1.));
    const double u = 0.5 - 0.5 * std::cos(progress * pi);
    const double pace = std::sin(progress * pi);
    const double stride = 2 * pi * 3 * u;
    const double x = 56 + 69 * (back ? 1 - u : u);
    const double bob = pace * std::cos(2 * stride) * 1.3 + std::sin(3 * t) * 0.55;
    const double look = (1 - pace) * (0.55 + 0.45 * std::sin(t * 2.2));
    cairo_save(cr);
    cairo_translate(cr, right ? c.w - x : x, c.h - 11);
    cairo_scale(cr, right ? -1.05 : 1.05, 1.05);
    ellipse(c, 0, 1, 27, 3.2, 0x160D31, 0.38);

    // Queue souple avec une extrémité qui suit le mouvement du corps.
    auto tail = [&](uint32_t color, double width) {
        const double fold = 1 - std::abs(direction);
        cairo_move_to(cr, -12 * direction, -12 + bob);
        cairo_curve_to(cr, -30 * direction, -10, (-27 + 4 * std::sin(t * 3)) * direction, -39 + 20 * fold,
                       (-37 + 5 * std::cos(t * 3)) * direction, -27 + 6 * std::sin(t * 2) + 10 * fold);
        c.color(color);
        cairo_set_line_width(cr, width);
        cairo_stroke(cr);
    };
    tail(rim, 7.8);
    tail(fur, 5.7);

    auto legs = [&](bool farSide) {
        for (int d : {-1, 1}) {
            const double a = stride + (farSide ? pi : 0) + (d == 1 ? pi : 0);
            const double base = d * 10 + (farSide ? 3 : -1) * direction;
            const double foot = base + 4 * pace * std::cos(a) * direction;
            const double lift = 4 * pace * std::max(0., std::sin(a));
            c.line(base, -10 + bob, foot, -3 - lift, rim, 7.2);
            c.line(base, -10 + bob, foot, -3 - lift, farSide ? shade : fur, 5.4);
            ellipse(c, foot + direction, -2.2 - lift, 3.7, 2.35, farSide ? shade : bib);
        }
    };
    legs(true);
    ellipse(c, 0, -13 + bob, 17.7, 11.6, rim);
    ellipse(c, 0, -13 + bob, 16.8, 10.6, fur);
    ellipse(c, 8 * direction, -11 + bob, 7, 8, bib);
    legs(false);

    cairo_translate(cr, (13 - look * 3) * direction, -24 + bob - 2 * look);
    cairo_rotate(cr, -0.22 * look * direction + 0.045 * std::sin(t * 3));
    // Les oreilles et les joues sont dessinées d'un seul trait.
    cairo_move_to(cr, -13, -3);
    cairo_line_to(cr, -12, -16);
    cairo_line_to(cr, -4, -10);
    cairo_curve_to(cr, -1, -11, 3, -11, 6, -10);
    cairo_line_to(cr, 12, -16);
    cairo_line_to(cr, 14, -3);
    cairo_curve_to(cr, 19, 15, -19, 15, -13, -3);
    paint(c, fur, rim, 1.1);
    const bool blink = std::fmod(t + (right ? 1.35 : 0.), 3.85) < 0.135;
    const double turn = 2.7 * pace * direction;
    for (int d : {-1, 1}) {
        cairo_move_to(cr, 10.9 * d, -12.4);
        cairo_line_to(cr, 11.6 * d, -6.5);
        cairo_line_to(cr, 7 * d, -8.7);
        c.color(0xF894AD);
        cairo_fill(cr);
        const double eye = 5 * d + turn;
        if (blink) {
            c.line(eye - 1.5, 0, eye + 1.5, 0, outline, 1.3);
        } else {
            ellipse(c, eye, -0.6, 2.35, 3.2, right ? 0xA6FBF1 : 0x805034);
            ellipse(c, eye, -1, 1.75, 2.65, 0x2F1842);
            ellipse(c, eye + 0.45, -2.15, 0.78, 0.88, 0xFFFFFF);
        }
        ellipse(c, 8 * d + turn, 3.1, 2.6, 1.35, 0xF88EA9, 0.8);
        c.line(10 * d, 3.6, 16 * d, 2, bib, 0.8);
        c.line(10 * d, 4.7, 16 * d, 5.5, bib, 0.8);
    }
    ellipse(c, turn, 4.4, 4.5, 2.85, bib);
    ellipse(c, turn, 2.5, 1.55, 1, 0xBA5679);
    for (int d : {-1, 1}) {
        c.line(turn, 3.5, turn + 1.6 * d, 4.6, outline, 0.7);
        ellipse(c, 4 * d - 2, 10, 4.3, 2.7, ribbon);
    }
    ellipse(c, -2, 11, 2.6, 2.6, gold);
    ellipse(c, -2.3, 10.4, 1, 1, 0xFFFBD4);
    cairo_restore(cr);
}

} // namespace

void drawGarden(Canvas &c, double t)
{
    // Couloirs de vol en dehors du panneau et du titre.
    struct Flight { double x, y, dx, dy, size, speed; uint32_t top, bottom; };
    const Flight flights[] = {
        {43, 107, 21, 33, 0.84, 0.86, 0x56E9E0, 0x508CE8},
        {476, 54, 33, 34, 0.86, 0.77, 0xF6A2F5, 0xAA70F3},
        {23, 366, 9, 159, 0.71, 0.47, 0xFFD04F, 0xFF7F47},
        {c.w - 24., 365, 9, 171, 0.76, 0.55, 0x6CEAF2, 0xA682FF},
    };
    int index = 0;
    for (const auto &f : flights) {
        const double phase = t * f.speed + index * 2.4;
        const double x = f.x + f.dx * std::sin(phase * 1.35);
        const double y = f.y + f.dy * std::sin(phase) + 4 * std::cos(phase * 5);
        const double tilt = 0.6 * std::cos(phase * 1.35) + 0.22 * std::sin(phase * 3);
        for (int k = 1; k <= 6; ++k) {
            const double prev = phase - k * 0.085;
            const double brightness = 0.5 + 0.5 * std::sin(t * 6 + k * 3);
            c.star(f.x + f.dx * std::sin(prev * 1.35) - k * tilt, f.y + f.dy * std::sin(prev) + k * 3,
                   1 + brightness * 2, gold, (7 - k) * 0.15);
        }
        butterfly(c, x, y, f.size, tilt, 18 * t + index * 3 + std::sin(t * 4), f.top, f.bottom);
        ++index;
    }
    kitten(c, t, false);
    kitten(c, t, true);
}
