#include <exec/types.h>
#include <graphics/gfx.h>
#include <hardware/custom.h>
#include <hardware/dmabits.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

extern struct Custom custom;

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200
#define BLOCK_SIZE 40
#define COPPER_LIST_SIZE 1024

UBYTE chunkyBuffer[SCREEN_WIDTH * SCREEN_HEIGHT]; // Chunky buffer for rendering
UWORD *copperList;                               // Copper list for gradient background

// Vertices of a cube
float cubeVertices[8][3] = {
    {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1}, // Back face
    {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}   // Front face
};

// Faces of the cube (each face is defined by 4 vertices)
int cubeFaces[6][4] = {
    {0, 1, 2, 3}, // Back face
    {4, 5, 6, 7}, // Front face
    {0, 4, 7, 3}, // Left face
    {1, 5, 6, 2}, // Right face
    {3, 2, 6, 7}, // Top face
    {0, 1, 5, 4}  // Bottom face
};

// Project a 3D point onto the 2D screen
void project(float vertex[3], int *x, int *y) {
    float scale = BLOCK_SIZE / (vertex[2] + 4.0f); // Simple perspective projection
    *x = (int)(SCREEN_WIDTH / 2 + vertex[0] * scale);
    *y = (int)(SCREEN_HEIGHT / 2 - vertex[1] * scale);
}

// Draw a filled face (using a solid color for simplicity)
void drawFace(UBYTE *buffer, int points[4][2], UBYTE color) {
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        int xMin = SCREEN_WIDTH, xMax = 0;
        for (int i = 0; i < 4; i++) {
            int x0 = points[i][0], y0 = points[i][1];
            int x1 = points[(i + 1) % 4][0], y1 = points[(i + 1) % 4][1];
            if (y0 <= y && y1 > y || y1 <= y && y0 > y) {
                int x = x0 + (y - y0) * (x1 - x0) / (y1 - y0);
                if (x < xMin) xMin = x;
                if (x > xMax) xMax = x;
            }
        }
        if (xMin < 0) xMin = 0;
        if (xMax >= SCREEN_WIDTH) xMax = SCREEN_WIDTH - 1;
        for (int x = xMin; x <= xMax; x++) {
            buffer[y * SCREEN_WIDTH + x] = color;
        }
    }
}

// Render the spinning cube
void renderCube(UBYTE *buffer, float angle) {
    memset(buffer, 0, SCREEN_WIDTH * SCREEN_HEIGHT); // Clear screen

    float transformedVertices[8][3];
    for (int i = 0; i < 8; i++) {
        memcpy(transformedVertices[i], cubeVertices[i], sizeof(float) * 3);
        // Rotate the cube around the Y-axis
        float x = transformedVertices[i][0];
        float z = transformedVertices[i][2];
        transformedVertices[i][0] = cos(angle) * x - sin(angle) * z;
        transformedVertices[i][2] = sin(angle) * x + cos(angle) * z;
    }

    // Draw each face of the cube with a solid color
    for (int i = 0; i < 6; i++) {
        int points[4][2];
        for (int j = 0; j < 4; j++) {
            project(transformedVertices[cubeFaces[i][j]], &points[j][0], &points[j][1]);
        }
        drawFace(buffer, points, 32 + i * 2); // Assign a unique color to each face
    }
}

// Setup a gradient background using the copper list
void setupCopperGradient() {
    copperList = (UWORD *)AllocMem(COPPER_LIST_SIZE * sizeof(UWORD), MEMF_CHIP | MEMF_CLEAR);
    if (!copperList) {
        exit(1); // Exit if memory allocation fails
    }

    int gradientHeight = SCREEN_HEIGHT;
    int numSteps = gradientHeight;

    for (int i = 0; i < numSteps; i++) {
        int shade = (i * 15) / SCREEN_HEIGHT; // Blue gradient
        copperList[i * 2] = (0x180 | i) << 8;  // Vertical position
        copperList[i * 2 + 1] = 0x0200 | shade; // Color value (COLOR00)
    }

    copperList[numSteps * 2] = 0xFFFF; // End of copper list

    custom.cop1lc = (ULONG)copperList; // Set the copper list in custom registers
    custom.dmacon = DMAF_SETCLR | DMAF_MASTER | DMAF_COPPER; // Enable copper DMA
}

// Chunky-to-planar conversion
void chunkyToPlanar(struct RastPort *rp, UBYTE *chunkyBuffer) {
    WritePixelArray8(rp, 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, chunkyBuffer, rp);
}

// Main function
int main() {
    struct Screen *screen = OpenScreenTags(NULL,
        SA_Width, SCREEN_WIDTH,
        SA_Height, SCREEN_HEIGHT,
        SA_Depth, 8, // 256 colors for AGA
        TAG_END);

    if (!screen) return 1;

    for (int i = 0; i < 256; i++) {
        SetRGB4(&screen->ViewPort, i, i / 16, i / 32, i / 64); // Palette gradient
    }

    setupCopperGradient(); // Apply the gradient

    struct Window *window = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Title, (ULONG)"Spinning Cube with Gradient",
        WA_Flags, WFLG_NOCAREREFRESH | WFLG_SIMPLE_REFRESH,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_CLOSEWINDOW,
        TAG_END);

    if (!window) {
        CloseScreen(screen);
        return 1;
    }

    struct RastPort *rp = window->RPort;
    BOOL running = TRUE;
    float angle = 0.0f;

    while (running) {
        renderCube(chunkyBuffer, angle);
        chunkyToPlanar(rp, chunkyBuffer);
        angle += 0.05f;

        WaitPort(window->UserPort);
        struct IntuiMessage *msg;
        while ((msg = (struct IntuiMessage *) GetMsg(window->UserPort)) != NULL) {
            if (msg->Class == IDCMP_CLOSEWINDOW || (msg->Class == IDCMP_RAWKEY && msg->Code == 0x45)) {
                running = FALSE;
            }
            ReplyMsg((struct Message *) msg);
        }
    }

    FreeMem(copperList, COPPER_LIST_SIZE * sizeof(UWORD)); // Free the copper list memory
    CloseWindow(window);
    CloseScreen(screen);
    return 0;
}
