#pragma once

struct Canvas;

// Baie des fées, en coordonnées logiques de la fenêtre.
void drawCove(Canvas &c, double time);
void drawChart(Canvas &c, int x, int y, int width, int height);
void drawCompass(Canvas &c, int x, int y, double time);
