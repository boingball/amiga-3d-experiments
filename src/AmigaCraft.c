#include <exec/types.h>
#include <graphics/gfx.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200
#define WORLD_SIZE 32
#define PLAYER_SPEED 1

UBYTE world[WORLD_SIZE][WORLD_SIZE][WORLD_SIZE];
UBYTE chunkyBuffer[SCREEN_WIDTH * SCREEN_HEIGHT]; // Chunky buffer for rendering

// Simple RNG for procedural world generation
int randomRange(int min, int max) {
    return min + (rand() % (max - min + 1));
}

// Initialize the world with a basic terrain
void initWorld() {
    for (int x = 0; x < WORLD_SIZE; x++) {
        for (int z = 0; z < WORLD_SIZE; z++) {
            int terrainHeight = randomRange(5, 15); // Ground level
            for (int y = 0; y < WORLD_SIZE; y++) {
                if (y < terrainHeight) {
                    world[x][y][z] = 1; // Ground blocks
                } else if (y == terrainHeight && randomRange(0, 10) > 6) {
                    // Generate a vertical tree trunk above ground
                    for (int h = 0; h < 3 && (y + h) < WORLD_SIZE; h++) {
                        world[x][y + h][z] = 2; // Tree trunk (vertical column)
                    }
                } else {
                    world[x][y][z] = 0; // Air
                }
            }
        }
    }
}

// Voxel raycasting routine
void renderVoxels(int playerX, int playerY, int playerZ) {
    memset(chunkyBuffer, 4, SCREEN_WIDTH * SCREEN_HEIGHT); // Blue sky (index 4)

    int voxelSize = 12; // Adjusted for correct aspect ratio
    int viewDistance = 40; // Maximum render distance
    float stepSize = 0.5f; // Smaller step size for better granularity

    for (int screenX = 0; screenX < SCREEN_WIDTH; screenX++) {
        for (int screenY = 0; screenY < SCREEN_HEIGHT; screenY++) {
            float dirX = (screenX - SCREEN_WIDTH / 2.0f) / voxelSize;
            float dirY = -(screenY - SCREEN_HEIGHT / 2.0f) / voxelSize;
            float dirZ = -1.0f; // Rays always move forward

            // Normalize ray direction
            float length = sqrt(dirX * dirX + dirY * dirY + dirZ * dirZ);
            dirX /= length;
            dirY /= length;
            dirZ /= length;

            // Start ray at player's position
            float rayX = playerX + 0.5f;
            float rayY = playerY + 0.5f;
            float rayZ = playerZ + 0.5f;

            // Traverse the ray
            for (float step = 0; step < viewDistance; step += stepSize) {
                int voxelX = (int)rayX;
                int voxelY = (int)rayY;
                int voxelZ = (int)rayZ;

                // Check if the ray is inside the world bounds
                if (voxelX >= 0 && voxelX < WORLD_SIZE &&
                    voxelY >= 0 && voxelY < WORLD_SIZE &&
                    voxelZ >= 0 && voxelZ < WORLD_SIZE) {
                    // Render the first non-air block encountered
                    if (world[voxelX][voxelY][voxelZ] != 0) {
                        chunkyBuffer[screenY * SCREEN_WIDTH + screenX] = world[voxelX][voxelY][voxelZ];
                        break; // Stop traversing further along this ray
                    }
                }

                // Move the ray forward
                rayX += dirX * stepSize;
                rayY += dirY * stepSize;
                rayZ += dirZ * stepSize;
            }
        }
    }
}

// Chunky-to-planar conversion routine
void chunkyToPlanar(struct RastPort *rp, UBYTE *chunkyBuffer) {
    WritePixelArray8(rp, 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, chunkyBuffer, rp);
}

// Handle player input
void handleInput(struct IntuiMessage *msg, int *playerX, int *playerY, int *playerZ, BOOL *running) {
    if (msg->Class == IDCMP_RAWKEY) {
        switch (msg->Code) {
            case 0x11: (*playerZ) -= PLAYER_SPEED; break; // Forward (W key)
            case 0x21: (*playerZ) += PLAYER_SPEED; break; // Backward (S key)
            case 0x20: (*playerX) -= PLAYER_SPEED; break; // Left (A key)
            case 0x22: (*playerX) += PLAYER_SPEED; break; // Right (D key)
            case 0x4C: (*playerY) -= PLAYER_SPEED; break; // Ascend (Up arrow)
            case 0x4D: (*playerY) += PLAYER_SPEED; break; // Descend (Down arrow)
            case 0x45: *running = FALSE; break; // Quit (Escape key)
        }
    }
}

int main() {
    struct Screen *screen = OpenScreenTags(NULL,
        SA_Width, SCREEN_WIDTH,
        SA_Height, SCREEN_HEIGHT,
        SA_Depth, 4,
        TAG_END);

    if (!screen) return 1;

    // Set the color palette
    SetRGB4(&screen->ViewPort, 0, 0, 0, 0);    // Black
    SetRGB4(&screen->ViewPort, 1, 0, 15, 0);  // Green for ground
    SetRGB4(&screen->ViewPort, 2, 8, 4, 0);   // Brown for tree trunks
    SetRGB4(&screen->ViewPort, 4, 0, 0, 15);  // Blue for sky

    struct Window *window = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Title, (ULONG)"AmigaCraft",
        WA_Flags, WFLG_NOCAREREFRESH | WFLG_SIMPLE_REFRESH,
        WA_IDCMP, IDCMP_RAWKEY | IDCMP_CLOSEWINDOW,
        TAG_END);

    if (!window) {
        CloseScreen(screen);
        return 1;
    }

    struct RastPort *rp = window->RPort;
    initWorld();

    // Player starting position
    int playerX = WORLD_SIZE / 2;
    int playerY = 20;  // Slightly above ground
    int playerZ = WORLD_SIZE - 10; // Looking toward the terrain

    BOOL running = TRUE;

    // Main game loop
    while (running) {
        renderVoxels(playerX, playerY, playerZ);
        chunkyToPlanar(rp, chunkyBuffer);

        WaitPort(window->UserPort);
        struct IntuiMessage *msg;
        while ((msg = (struct IntuiMessage *) GetMsg(window->UserPort)) != NULL) {
            if (msg->Class == IDCMP_CLOSEWINDOW) {
                running = FALSE;
            } else {
                handleInput(msg, &playerX, &playerY, &playerZ, &running);
            }
            ReplyMsg((struct Message *) msg);
        }
    }

    CloseWindow(window);
    CloseScreen(screen);
    return 0;
}
