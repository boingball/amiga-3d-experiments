#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <math.h>

extern void Delay(ULONG ticks);

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 256
#define BLOCK_SIZE 20
#define CENTER_X (SCREEN_WIDTH / 2)
#define CENTER_Y (SCREEN_HEIGHT / 2)
#define DEPTH 200 // Distance from viewer for perspective

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

// Rotation angles
float angleX = 0, angleY = 0, angleZ = 0;

// Light source position
float lightX = 1, lightY = 1, lightZ = 1;

// Double buffering
struct BitMap *bitmap[2];
int currentBuffer = 0;

// 3D Point structure
typedef struct {
    float x, y, z;
} Point3D;

// 3D block positions for the "M"
Point3D positions[] = {
    {-3, 3, 0}, {-3, 2, 0}, {-3, 1, 0}, {-3, 0, 0}, {-3, -1, 0}, {-3, -2, 0}, {-3, -3, 0}, // Left vertical
    {3, 3, 0}, {3, 2, 0}, {3, 1, 0}, {3, 0, 0}, {3, -1, 0}, {3, -2, 0}, {3, -3, 0},        // Right vertical
    {-2, 0, 0}, {-1, -1, 0}, {0, 0, 0}, {1, -1, 0}, {2, 0, 0}                             // Middle diagonal
};

// Function to rotate a 3D point around the X-axis
void rotateX(Point3D *p, float angle) {
    float y = p->y * cos(angle) - p->z * sin(angle);
    float z = p->y * sin(angle) + p->z * cos(angle);
    p->y = y;
    p->z = z;
}

// Function to rotate a 3D point around the Y-axis
void rotateY(Point3D *p, float angle) {
    float x = p->x * cos(angle) + p->z * sin(angle);
    float z = -p->x * sin(angle) + p->z * cos(angle);
    p->x = x;
    p->z = z;
}

// Function to rotate a 3D point around the Z-axis
void rotateZ(Point3D *p, float angle) {
    float x = p->x * cos(angle) - p->y * sin(angle);
    float y = p->x * sin(angle) + p->y * cos(angle);
    p->x = x;
    p->y = y;
}

// Function to project a 3D point onto a 2D screen
void project(Point3D *p, int *screenX, int *screenY) {
    float factor = DEPTH / (DEPTH + p->z);
    *screenX = CENTER_X + (int)(p->x * BLOCK_SIZE * factor);
    *screenY = CENTER_Y - (int)(p->y * BLOCK_SIZE * factor);
}

// Compute shading based on light direction
int compute_shading(Point3D *normal) {
    float magnitude = sqrt(lightX * lightX + lightY * lightY + lightZ * lightZ);
    float lightNormX = lightX / magnitude;
    float lightNormY = lightY / magnitude;
    float lightNormZ = lightZ / magnitude;

    float dot = normal->x * lightNormX + normal->y * lightNormY + normal->z * lightNormZ;
    int intensity = (int)((dot + 1) * 7); // Scale between 0 and 14
    if (intensity < 0) intensity = 0;
    if (intensity > 15) intensity = 15;

    return intensity;
}

// Draw a single block with shading
void draw_block(struct RastPort *rp, int x, int y, int shading) {
    SetAPen(rp, shading);
    int size = BLOCK_SIZE / 2; // Half size for better scaling
    Move(rp, x - size, y - size);
    Draw(rp, x + size, y - size);
    Draw(rp, x + size, y + size);
    Draw(rp, x - size, y + size);
    Draw(rp, x - size, y - size);
}

// Draw the Minecraft "M" with 3D rotation, projection, and shading
void draw_m(struct RastPort *rp) {
    int num_blocks = sizeof(positions) / sizeof(positions[0]);

    for (int i = 0; i < num_blocks; i++) {
        Point3D p = positions[i];
        Point3D normal = {0, 0, 1}; // Default face normal

        // Apply 3D rotations
        rotateX(&p, angleX);
        rotateY(&p, angleY);
        rotateZ(&p, angleZ);

        rotateX(&normal, angleX);
        rotateY(&normal, angleY);
        rotateZ(&normal, angleZ);

        // Project the 3D point to 2D
        int screenX, screenY;
        project(&p, &screenX, &screenY);

        // Compute shading
        int shading = compute_shading(&normal);

        // Draw the block with shading
        draw_block(rp, screenX, screenY, shading);
    }
}

// Handle user input for rotation and quitting
void handle_input(int *running, struct Window *window) {
    struct IntuiMessage *msg;
    while ((msg = (struct IntuiMessage *)GetMsg(window->UserPort))) {
        if (msg->Class == IDCMP_RAWKEY) {
            switch (msg->Code) {
                case 0x45: // ESC key
                    *running = 0;
                    break;
                case 0x4E: // Right arrow
                    angleY += 0.1; // Rotate around Y-axis
                    break;
                case 0x4F: // Left arrow
                    angleY -= 0.1; // Rotate around Y-axis
                    break;
                case 0x4C: // Up arrow
                    angleX += 0.1; // Rotate around X-axis
                    break;
                case 0x4D: // Down arrow
                    angleX -= 0.1; // Rotate around X-axis
                    break;
                case 0x50: // 'Z' key
                    angleZ += 0.1; // Rotate around Z-axis
                    break;
                case 0x51: // 'X' key
                    angleZ -= 0.1; // Rotate around Z-axis
                    break;
                default:
                    break;
            }
        }
        ReplyMsg((struct Message *)msg);
    }
}

int main() {
    struct Screen *screen;
    struct Window *window;
    struct RastPort *rp;
    int running = 1;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);

    if (!IntuitionBase || !GfxBase) {
        return 1;
    }

    screen = OpenScreenTags(NULL,
                            SA_Width, SCREEN_WIDTH,
                            SA_Height, SCREEN_HEIGHT,
                            SA_Depth, 4,
                            SA_Title, (ULONG)"Minecraft M 3D",
                            TAG_END);

    if (!screen) {
        CloseLibrary((struct Library *)GfxBase);
        CloseLibrary((struct Library *)IntuitionBase);
        return 1;
    }

    window = OpenWindowTags(NULL,
                             WA_CustomScreen, (ULONG)screen,
                             WA_Flags, WFLG_SIMPLE_REFRESH | WFLG_ACTIVATE | WFLG_GIMMEZEROZERO,
                             WA_IDCMP, IDCMP_RAWKEY, // Enable keyboard input
                             WA_Width, SCREEN_WIDTH,
                             WA_Height, SCREEN_HEIGHT,
                             WA_Title, (ULONG)"Minecraft M Viewer",
                             TAG_END);

    if (!window) {
        CloseScreen(screen);
        CloseLibrary((struct Library *)GfxBase);
        CloseLibrary((struct Library *)IntuitionBase);
        return 1;
    }

    // Initialize double buffering
    bitmap[0] = AllocBitMap(SCREEN_WIDTH, SCREEN_HEIGHT, 4, BMF_CLEAR, screen->RastPort.BitMap);
    bitmap[1] = AllocBitMap(SCREEN_WIDTH, SCREEN_HEIGHT, 4, BMF_CLEAR, screen->RastPort.BitMap);
    rp = window->RPort;

    while (running) {
        handle_input(&running, window);

        // Draw to off-screen buffer
        struct RastPort bufferRP;
        InitRastPort(&bufferRP);
        bufferRP.BitMap = bitmap[currentBuffer];

        SetRast(&bufferRP, 0); // Clear the buffer

        // Draw the 3D rotated "M"
        SetAPen(&bufferRP, 1);
        draw_m(&bufferRP);

        // Copy the buffer to the screen
        BltBitMap(bitmap[currentBuffer], 0, 0, screen->RastPort.BitMap, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0xC0, 0xFF, NULL);

        currentBuffer = 1 - currentBuffer; // Swap buffers

        // Limit the frame rate
        Delay(2);
    }

    CloseWindow(window);
    CloseScreen(screen);

    FreeBitMap(bitmap[0]);
    FreeBitMap(bitmap[1]);

    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);

    return 0;
}
