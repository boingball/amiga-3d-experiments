#include <exec/types.h>
#include <intuition/intuitionbase.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuitionbase.h>
#include <libraries/dos.h>
#include <hardware/custom.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/dos.h>
#include <exec/execbase.h>
#include <utility/tagitem.h>
#include <proto/exec.h> // For GetMsg and ReplyMsg
#include <stdlib.h>
#include <stdio.h>      // For printf
#include <intuition/screens.h>
#include <intuition/window.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 256
#define DEPTH 4

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Screen *screen;
struct Window *window;
struct RastPort *rastPort;

if (!(IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 0))) {
    printf("Error: Unable to open intuition.library\n");
    exit(1);
}

if (!(GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 0))) {
    printf("Error: Unable to open graphics.library\n");
    CloseLibrary((struct Library *)IntuitionBase);
    exit(1);
}

// Rotation angles
float angleX = 0, angleY = 0;

// Function to draw a filled triangle for the tree
void drawTriangle(struct RastPort *rp, int x1, int y1, int x2, int y2, int x3, int y3, int color) {
    SetAPen(rp, color);
    Move(rp, x1, y1);
    Draw(rp, x2, y2);
    Draw(rp, x3, y3);
    Draw(rp, x1, y1);
    // Fill the triangle
    AreaMove(rp, x1, y1);
    AreaDraw(rp, x2, y2);
    AreaDraw(rp, x3, y3);
    AreaEnd(rp);
}

// Function to draw the tree
void drawTree(struct RastPort *rp, int centerX, int centerY, float scale) {
    int levels = 5;
    int levelHeight = 20 * scale;
    int baseWidth = 100 * scale;

    for (int i = 0; i < levels; i++) {
        int topX = centerX;
        int topY = centerY - i * levelHeight;
        int leftX = centerX - baseWidth / 2 + i * 10 * scale;
        int rightX = centerX + baseWidth / 2 - i * 10 * scale;

        drawTriangle(rp, leftX, topY + levelHeight, rightX, topY + levelHeight, topX, topY, 2); // Green
    }
}

// Function to draw presents as cubes
void drawPresents(struct RastPort *rp, int baseX, int baseY) {
    // Present 1
    SetAPen(rp, 4); // Cyan
    RectFill(rp, baseX - 40, baseY, baseX, baseY + 40);
    // Present 2
    SetAPen(rp, 1); // Black
    RectFill(rp, baseX + 10, baseY, baseX + 50, baseY + 40);
}

// Function to draw lights on the tree
void drawLights(struct RastPort *rp, int centerX, int centerY, float scale, int frame) {
    int lightPositions[][2] = {
        {0, -30}, {20, -60}, {-20, -60}, {30, -90}, {-30, -90}};
    int numLights = sizeof(lightPositions) / sizeof(lightPositions[0]);

    for (int i = 0; i < numLights; i++) {
        int x = centerX + lightPositions[i][0] * scale;
        int y = centerY + lightPositions[i][1] * scale;
        int color = (frame % 2 == 0) ? 3 : 5; // Alternate colors
        SetAPen(rp, color);
        RectFill(rp, x - 2, y - 2, x + 2, y + 2);
    }
}

// Clear the screen
void clearScreen(struct RastPort *rp) {
    SetAPen(rp, 0); // Background color
    RectFill(rp, 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
}

// Handle rotation based on input
void handleInput() {
    struct IntuiMessage *msg;
    while ((msg = (struct IntuiMessage *)GetMsg(window->UserPort))) {
        if (msg->Class == IDCMP_RAWKEY) {
            switch (msg->Code) {
                case 0x4C: // Left arrow
                    angleY -= 5;
                    break;
                case 0x4E: // Right arrow
                    angleY += 5;
                    break;
                case 0x4D: // Up arrow
                    angleX -= 5;
                    break;
                case 0x4F: // Down arrow
                    angleX += 5;
                    break;
                case 0x10: // Q key
                    exit(0);
            }
        }
        ReplyMsg((struct Message *)msg);
    }
}

// Main loop
void mainLoop() {
    int frame = 0;
    while (1) {
        clearScreen(rastPort);

        // Draw tree and elements
        drawTree(rastPort, SCREEN_WIDTH / 2, SCREEN_HEIGHT - 50, 1.0);
        drawLights(rastPort, SCREEN_WIDTH / 2, SCREEN_HEIGHT - 50, 1.0, frame);
        drawPresents(rastPort, SCREEN_WIDTH / 2 - 40, SCREEN_HEIGHT - 10);

        handleInput();

        frame++;
        Delay(2); // Simulate ~30 FPS
    }
}

// Open the screen
void openScreen() {
    screen = OpenScreenTags(NULL,
        SA_Depth, DEPTH,
        SA_Width, SCREEN_WIDTH,
        SA_Height, SCREEN_HEIGHT,
        SA_Title, (ULONG)"Amiga Christmas Tree",
        SA_Type, CUSTOMSCREEN,
        TAG_END);

    if (!screen) {
        printf("Failed to open screen\n");
        exit(1);
    }

    window = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Title, (ULONG)"Amiga Tree with Rotation",
        WA_Width, SCREEN_WIDTH,
        WA_Height, SCREEN_HEIGHT,
        WA_Flags, WFLG_CLOSEGADGET | WFLG_SIMPLE_REFRESH | WFLG_ACTIVATE,
        TAG_END);

    if (!window) {
        printf("Failed to open window\n");
        CloseScreen(screen);
        exit(1);
    }

    rastPort = window->RPort;
}

// Main entry point
int main() {
    openScreen();
    mainLoop();
    return 0;
}
