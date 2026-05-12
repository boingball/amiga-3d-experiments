#include <exec/types.h>
#include <graphics/gfx.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <stdlib.h>
#include <time.h>

#define TREE_HEIGHT 200
#define TREE_WIDTH 150
#define TREE_LEVELS 5
#define LIGHT_COUNT 20

struct Light {
    int x, y;
    UBYTE color;
    BOOL on;
};

struct Light lights[LIGHT_COUNT];

// Fill a triangle using horizontal scanlines
void fillTriangle(struct RastPort *rp, int x1, int y1, int x2, int y2, int x3, int y3, UBYTE color, int width, int height) {
    // Sort vertices by y-coordinate (y1 <= y2 <= y3)
    if (y2 < y1) { int temp = y1; y1 = y2; y2 = temp; temp = x1; x1 = x2; x2 = temp; }
    if (y3 < y1) { int temp = y1; y1 = y3; y3 = temp; temp = x1; x1 = x3; x3 = temp; }
    if (y3 < y2) { int temp = y2; y2 = y3; y3 = temp; temp = x2; x2 = x3; x3 = temp; }

    SetAPen(rp, color);

    // Draw the triangle line by line
    for (int y = y1; y <= y3; y++) {
        if (y < 0 || y >= height) continue; // Ensure y is within bounds
        int xStart = x1, xEnd = x1;

        if (y <= y2 && y2 != y1) {
            xStart = x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        } else if (y2 != y3) {
            xStart = x2 + (x3 - x2) * (y - y2) / (y3 - y2);
        }

        xEnd = x1 + (x3 - x1) * (y - y1) / (y3 - y1);

        if (xStart > xEnd) { int temp = xStart; xStart = xEnd; xEnd = temp; }
        if (xStart < 0) xStart = 0;
        if (xEnd >= width) xEnd = width - 1;

        RectFill(rp, xStart, y, xEnd, y);
    }
}

// Draw the tree shape
void drawTree(struct RastPort *rp, int windowWidth, int windowHeight) {
    SetAPen(rp, 2); // Green for the tree
    for (int level = 0; level < TREE_LEVELS; level++) {
        int topX = windowWidth / 2;
        int topY = (windowHeight - TREE_HEIGHT) + (TREE_HEIGHT / TREE_LEVELS) * level;
        int baseWidth = TREE_WIDTH - (TREE_WIDTH / TREE_LEVELS) * level;
        int baseHeight = topY + (TREE_HEIGHT / TREE_LEVELS);

        fillTriangle(rp,
                     topX, topY,                  // Top point
                     topX - baseWidth / 2, baseHeight, // Left point
                     topX + baseWidth / 2, baseHeight, // Right point
                     2, windowWidth, windowHeight); // Green color
    }

    // Draw the tree trunk
    SetAPen(rp, 3); // Brown for the trunk
    int trunkX1 = windowWidth / 2 - 10;
    int trunkX2 = windowWidth / 2 + 10;
    int trunkY1 = windowHeight - 20;
    int trunkY2 = windowHeight;
    if (trunkX1 < 0) trunkX1 = 0;
    if (trunkX2 >= windowWidth) trunkX2 = windowWidth - 1;
    if (trunkY1 < 0) trunkY1 = 0;
    if (trunkY2 >= windowHeight) trunkY2 = windowHeight - 1;

    RectFill(rp, trunkX1, trunkY1, trunkX2, trunkY2);
}

// Initialize the lights on the tree
void initLights(int windowWidth, int windowHeight) {
    srand(time(NULL));
    for (int i = 0; i < LIGHT_COUNT; i++) {
        lights[i].x = windowWidth / 2 + (rand() % TREE_WIDTH) - TREE_WIDTH / 2;
        lights[i].y = (windowHeight - TREE_HEIGHT) + (rand() % TREE_HEIGHT);
        lights[i].color = 4 + (rand() % 4); // Random bright colors
        lights[i].on = rand() % 2; // Random initial state
    }
}

// Draw the flashing lights
void drawLights(struct RastPort *rp) {
    for (int i = 0; i < LIGHT_COUNT; i++) {
        if (lights[i].on) {
            SetAPen(rp, lights[i].color);
            RectFill(rp, lights[i].x - 2, lights[i].y - 2, lights[i].x + 2, lights[i].y + 2);
        }
    }
}

// Toggle the lights on and off
void toggleLights() {
    for (int i = 0; i < LIGHT_COUNT; i++) {
        lights[i].on = !lights[i].on;
    }
}

int main() {
    struct Window *window;
    struct RastPort *rp;

    // Open a window on the Workbench desktop
    window = OpenWindowTags(NULL,
        WA_Left, 100,
        WA_Top, 50,
        WA_Width, 320,
        WA_Height, 256,
        WA_Title, (ULONG)"Amiga Christmas Tree",
        WA_Flags, WFLG_NOCAREREFRESH | WFLG_SIMPLE_REFRESH,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_CLOSEWINDOW,
        TAG_END);

    if (!window) {
        return 1; // Exit if the window cannot be opened
    }

    rp = window->RPort;

    int windowWidth = window->Width;
    int windowHeight = window->Height;

    // Set up color palette
    SetRGB4(&window->WScreen->ViewPort, 2, 0, 15, 0); // Green
    SetRGB4(&window->WScreen->ViewPort, 3, 8, 4, 0);  // Brown
    SetRGB4(&window->WScreen->ViewPort, 4, 15, 0, 0); // Red
    SetRGB4(&window->WScreen->ViewPort, 5, 15, 15, 0); // Yellow
    SetRGB4(&window->WScreen->ViewPort, 6, 0, 0, 15); // Blue
    SetRGB4(&window->WScreen->ViewPort, 7, 0, 15, 15); // Cyan

    // Initialize the lights
    initLights(windowWidth, windowHeight);

    BOOL running = TRUE;
    while (running) {
        // Clear the window background
        SetAPen(rp, 0); // Black background (transparent in some themes)
        RectFill(rp, 0, 0, windowWidth - 1, windowHeight - 1);

        // Draw the tree and lights
        drawTree(rp, windowWidth, windowHeight);
        drawLights(rp);

        // Toggle the lights every frame
        toggleLights();

        // Handle events
        WaitTOF(); // Delay for smooth animation
        WaitPort(window->UserPort);
        struct IntuiMessage *msg;
        while ((msg = (struct IntuiMessage *) GetMsg(window->UserPort)) != NULL) {
            if (msg->Class == IDCMP_CLOSEWINDOW || (msg->Class == IDCMP_RAWKEY && msg->Code == 0x45)) {
                running = FALSE;
            }
            ReplyMsg((struct Message *) msg);
        }
    }

    // Clean up
    CloseWindow(window);

    return 0;
}
