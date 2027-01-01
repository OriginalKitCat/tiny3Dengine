#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#define outputHeight 400
#define outputWidth 400
#define viewPointDepht 0
#define SCALE 2

typedef struct {
    unsigned char r, g, b;
} Color;

Color img[outputHeight * outputWidth];

Color black = {0, 0, 0};

typedef struct
{
    float x, y;
} Point2D;

typedef struct
{
    float x, y, z;
} Point3D;

float rot_angle = 1.0;

const Point3D cube[] =
{
    {0.5, 0.5, 0.5},
    {0.5, -0.5, 0.5},
    {-0.5, 0.5, 0.5},
    {-0.5, -0.5, 0.5},

    {0.5, 0.5, -0.5},
    {0.5, -0.5, -0.5},
    {-0.5, 0.5, -0.5},
    {-0.5, -0.5, -0.5}
};

Point3D currentObject[] = {};

void clearScreen(void) {
    for (int i = 0; i < outputWidth * outputHeight; i++) img[i] = (Color){0, 0, 0};
}

void changePixel(int x, int y, Color c) {
    if (x < outputWidth && x >= 0 && y < outputHeight && y >= 0) {
        img[y * outputWidth + x] = c;
    }
}

void changePixelPoint2D(Point2D p, Color c) {
    changePixel(p.x, p.y, c);
}

std::vector<Point3D> get_obj_data(const char* filename) {

    std::string line;
    std::vector<Point3D> vertices;
    
    std::ifstream input(filename);
    if (input.fail())
	{
		return vertices;
	}

    while (std::getline(input, line)) {

        std::istringstream iss(line);
        std::string type;

        iss >> type; 

        if (type == "v") {
            Point3D v;

            if (iss >> v.x >> v.y >> v.z) {
                vertices.push_back(v);
            }
        }
    }

    return vertices;
}

void drawBresenhamLine(int x0, int y0, int x1, int y1) { // Took me some youtube tutorials to figure out
    int dx = x1 - x0;
    int dy = y1 - y0;

    if (dx != 0) {
        int y = y0;
        int p = 2*dy - dx;
        for (int i = 0; i <= dx; i++) {
            changePixel(x0 + i, y, {255, 255, 255});
            if (p >= 0) {
                y += 1;
                p = p - 2*dx;
            }
            p = p + 2*dy;
        }
    }
}

void draw_polygon(const std::vector<Point3D>& points) {

}

Point2D OnScreen(Point2D p) {
    return {
        (p.x + 1) * outputWidth / 2,
        (1 - p.y) * outputHeight / 2
    };
}

Point2D Project3D(Point3D p) {
    return {
        p.x / p.z,
        p.y / p.z
    };
}

Point3D averagePoints(const Point3D points[], int points_size) {
    Point3D avg = {0, 0, 0};

    for (int i = 0; i < points_size; ++i) {
        avg.x += points[i].x;
        avg.y += points[i].y;
        avg.z += points[i].z;
    }

    avg.x /= points_size;
    avg.y /= points_size;
    avg.z /= points_size;
    return avg;
}


Point3D rotateXZ(Point3D p, float angle, Point3D middle) {
    const float c = cosf(angle);
    const float s = sinf(angle);

    const float x = p.x - middle.x;
    const float z = p.z - middle.z;

    return {
        x * c - z * s + middle.x,
        p.y,
        x * s + z * c + middle.z
    };
}



void setup(void) {
    clearScreen();
    // drawBresenhamLine(1, 1, 90, 12);
    changePixelPoint2D(OnScreen(Project3D({0, 0.5, 3})), {255, 255, 255});
}

std::vector<Point3D> imported_obj;

void update(float t) {
    clearScreen();
    const Point3D* vs = cube;
    vs = imported_obj.data();

    float dt = 0;
    rot_angle = 0.3*M_PI*t;
    // int vs_size = sizeof(vs) / sizeof(vs[0]); // For arrays in the code
    int vs_size = imported_obj.size(); // For imported array
    if (vs_size == 0) return;
    Point3D center = averagePoints(vs, vs_size);
    center.z += t;

    for (int i = 0; i < vs_size; i++) {
        Point3D p = vs[i];
        p.z += t;

        if (p.z > viewPointDepht + 0.1f) {
            // Not neeeded anymore as now in ChangePixel() overflow is prevented but keeping that as maybe maybe need it later...
            // Point2D projected_p = Project3D(p);
            // if (projected_p.x >= -1 && projected_p.x < 1 && projected_p.y > -1 && projected_p.y <= 1) {
            //     changePixelPoint2D(OnScreen(projected_p), (Color){100, 100, 255});
            // }
            changePixelPoint2D(OnScreen(Project3D(rotateXZ(p, rot_angle, center))), (Color){100, 255, 50});
            
        }
        
    }
    // Point3D p = {0.5, 0.5, 1 + t};
    // changePixelPoint2D(OnScreen(Project3D(p)), (Color){100, 255, 50});
}

int main(int argc, char **argv) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *win = SDL_CreateWindow("renderer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        outputWidth * SCALE, outputHeight * SCALE, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING, outputWidth, outputHeight);

    int running = 1;
    imported_obj = get_obj_data("blender/low-poly-porsche.obj");
    Uint64 start = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency(); // dsfdsf

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
        }

        float t = (float)(SDL_GetPerformanceCounter() - start) / freq;
        update(t);

        SDL_UpdateTexture(tex, NULL, img, outputWidth * sizeof(Color));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);  // stretches 100x100 to the window
        SDL_RenderPresent(ren);                // vsync paces this to the monitor rate
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}