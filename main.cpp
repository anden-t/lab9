#define cimg_use_jpeg
#define cimg_OS 1

#include <iostream> 
#include <cmath>
#include <functional>
#include "cimg/CImg.h"

using namespace std;
using namespace cimg_library;

unsigned char black[3] = { 0, 0, 0 };
unsigned char red[3] = { 255, 0, 0 };

struct point{
    int x;
    int y;
};

struct line{
    point p1;
    point p2;
    uint8_t code1;
    uint8_t code2;
};

uint8_t computeCode(const point& p, const point& window1, const point& window2)
{
    uint8_t code = 0;
    code |= p.x < window1.x;
    code |= ((p.y < window1.y) << 1);
    code |= ((p.y > window2.y) << 2);
    code |= ((p.x > window2.x) << 3);
    return code;
}

void midpoint(CImg<unsigned char>& image, const point& p1, const point& p2, const point& window1, const point& window2)
{
    uint8_t code1 = computeCode(p1, window1, window2);
    uint8_t code2 = computeCode(p2, window1, window2);

    if (!(code1 | code2))
    {
        image.draw_line(p1.x, p1.y, p2.x, p2.y, black);
        return;
    }

    if (code1 & code2) return;

    point mid;
    mid.x = (p1.x + p2.x) / 2;
    mid.y = (p1.y + p2.y) / 2;

    if ((p1.x == mid.x && p1.y == mid.y) || (p2.x == mid.x && p2.y == mid.y))
    {
        if (code1 == 0) image.draw_point(p1.x, p1.y, black);
        if (code2 == 0) image.draw_point(p2.x, p2.y, black);
        return;
    }

    midpoint(image, p1, mid, window1, window2);
    midpoint(image, mid, p2, window1, window2);
}

void midpointDivision(CImg<unsigned char>& image, line* lines, int lines_count, const point& window1, const point& window2)
{
    for (int i = 0; i < lines_count; i++)
    {
        line &l = lines[i];
        
        uint8_t code1 = computeCode(l.p1, window1, window2);
        uint8_t code2 = computeCode(l.p2, window1, window2);

        if (!(code1 | code2))
        {
            image.draw_line(l.p1.x, l.p1.y, l.p2.x, l.p2.y, black);
            continue;
        }

        if (code1 & code2) continue;

        midpoint(image, l.p1, l.p2, window1, window2);
    }
}

void sutherlandCohen(CImg<unsigned char>& image, line* lines, int lines_count, const point& window1, const point& window2)
{
    for (int i = 0; i < lines_count; i++)
    {
        line &l = lines[i];
        while (1)
        {
            l.code1 = computeCode(l.p1, window1, window2);
            l.code2 = computeCode(l.p2, window1, window2);
    
            if(!(l.code1 | l.code2))
            {
                image.draw_line(l.p1.x, l.p1.y, l.p2.x, l.p2.y, black);
                break;
            }
    
            if (l.code1 & l.code2) break;
    
            if (!l.code1 && l.code2)
            {
                point temp_point = l.p1;
                uint8_t temp_code = l.code1;
                l.p1 = l.p2;
                l.code1 = l.code2;
                l.p2 = temp_point;
                l.code2 = temp_code;
            }
    
            bool vertical = l.p1.x == l.p2.x;
            bool horizontal = l.p1.y == l.p2.y;
            
            if(!vertical && !horizontal)
            {
                double k = ((double)(l.p2.y - l.p1.y)) / (double)(l.p2.x - l.p1.x);
                double b = (int)((double)l.p2.y - (k * (double)l.p2.x));
                
                //левее
                if(l.code1 & 0b00000001)
                {
                    l.p1.x = window1.x;
                    l.p1.y = k * l.p1.x + b;
                }
                //правее
                else if (l.code1 & 0b00001000)
                {
                    l.p1.x = window2.x;
                    l.p1.y = k * l.p1.x + b;
                }
                //выше
                else if (l.code1 & 0b00000010)
                {
                    l.p1.y = window1.y;
                    l.p1.x = (l.p1.y - b) / k;
                }
                //ниже
                else if (l.code1 & 0b00000100)
                {
                    l.p1.y = window2.y;
                    l.p1.x = (l.p1.y - b) / k;
                }
            }
            else if (vertical)
            {
                // выше
                if(l.code1 & 0b00000010)
                    l.p1.y = window1.y;
                // ниже
                else if (l.code1 & 0b00000100)
                    l.p1.y = window2.y;
            }
            else if (horizontal)
            {
                // левее
                if(l.code1 & 0b00000001)
                    l.p1.x = window1.x;
                // правее
                else if (l.code1 & 0b00001000)
                    l.p1.x = window2.x;
            }
        }
    }
}

void drawLines(CImg<unsigned char>& image, line* lines, int lines_count)
{
    unsigned char black[3] = {0, 0, 0};
    for (int i = 0; i < lines_count; i++)
        image.draw_line(lines[i].p1.x, lines[i].p1.y, lines[i].p2.x, lines[i].p2.y, black);
}

void drawLinesWindow(CImg<unsigned char>& image, line* lines, int lines_count, point window1, point window2)
{    
    image.draw_line(window1.x, window1.y, window1.x, window2.y, red);
    image.draw_line(window1.x, window2.y, window2.x, window2.y, red);
    image.draw_line(window2.x, window2.y, window2.x, window1.y, red);
    image.draw_line(window2.x, window1.y, window1.x, window1.y, red);

    drawLines(image, lines, lines_count);
}

int main(int argc, char* argv[]) {
    point window1, window2; 
    line* lines;
    int lines_count = 0;

    if(argc == 2 && !(strcmp(argv[1], "test")))
    {
        window1.x = 100; window1.y = 100;
        window2.x = 200; window2.y = 200;
        lines_count = 4;
        lines = new line[lines_count];
        
        lines[0].p1.x = 80; lines[0].p1.y = 120;
        lines[0].p2.x = 220; lines[0].p2.y = 150;

        lines[1].p1.x = 40; lines[1].p1.y = 30;
        lines[1].p2.x = 280; lines[1].p2.y = 270;

        lines[2].p1.x = 110; lines[2].p1.y = 20;
        lines[2].p2.x = 110; lines[2].p2.y = 180;

        lines[3].p1.x = 140; lines[3].p1.y = 150;
        lines[3].p2.x = 240; lines[3].p2.y = 150;
    }
    else
    {
        cout << "Введите координаты X, Y верхнего левого угла окна: ";
        cin >> window1.x;
        cin >> window1.y;
        cout << "Введите координаты X, Y нижнего правого угла окна: ";
        cin >> window2.x;
        cin >> window2.y;
        
        cout << "Введите количество линий: ";
        cin >> lines_count;

        lines = new line[lines_count];

        for (size_t i = 0; i < lines_count; i++)
        {
            cout << "Введите координаты X Y первой точки прямой " << i + 1 << ": ";
            cin >> lines[i].p1.x;
            cin >> lines[i].p1.y;

            cout << "Введите координаты X Y второй точки прямой " << i + 1 << ": ";
            cin >> lines[i].p2.x;
            cin >> lines[i].p2.y;
        }
    }
    
    
    CImg<unsigned char> image(300, 300, 1, 3);
    CImg<unsigned char> sutherlandCohenImage(300, 300, 1, 3);
    CImg<unsigned char> midpointImage(300, 300, 1, 3);

    image.fill(255, 255, 255);
    sutherlandCohenImage.fill(255, 255, 255);
    midpointImage.fill(255, 255, 255);

    drawLinesWindow(image, lines, lines_count, window1, window2);

    line* lines1 = new line[lines_count];
    memcpy(lines1, lines, sizeof(line) * lines_count);
    sutherlandCohen(sutherlandCohenImage, lines1, lines_count, window1, window2);


    line* lines2 = new line[lines_count];
    memcpy(lines2, lines, sizeof(line) * lines_count);
    midpointDivision(midpointImage, lines2, lines_count, window1, window2);

    image.save_pnm_p3("lines.ppm");
    sutherlandCohenImage.save_pnm_p3("output_sutherlandCohen.ppm");
    midpointImage.save_pnm_p3("output_midpoint.ppm");
    image.display("Source lines and clipping window");
    sutherlandCohenImage.display("Sutherland-Cohen clipping");
    midpointImage.display("Midpoint division clipping");

    delete lines;
    delete lines1;
    delete lines2;

    return 0;    
}