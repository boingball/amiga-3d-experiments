#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/view.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <stdlib.h>
#include <stdio.h>

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

// Function to draw the Christmas tree
void drawTree(struct RastPort *rp, int x, int y, int size) {
    // Tree dimensions
    int height = size * 2;
    int width = size;
    int trunkHeight = size / 3;
    int trunkWidth = size / 4;

    // Draw the foliage (triangle shape)
    SetAPen(rp, 2);  // Green color
    Move(rp, x, y);
    Draw(rp, x - width / 2, y + height);
    Draw(rp, x + width / 2, y + height);
    Draw(rp, x, y);

    // Draw the trunk (rectangle)
    SetAPen(rp, 1);  // Brown color
    RectFill(rp, x - trunkWidth / 2, y + height, x + trunkWidth / 2, y + height + trunkHeight);

    // Add lights (dots on the tree)
    int i;
    for (i = 1; i < height; i += 20) {
        SetAPen(rp, (rand() % 6) + 3);  // Random bright colors
        WritePixel(rp, x - (rand() % (width / 2)), y + i);
        WritePixel(rp, x + (rand() % (width / 2)), y + i);
    }
}

int main() {
    struct Screen *screen;
    struct RastPort *rp;

    // Lock the public screen
    screen = LockPubScreen(NULL);
    if (!screen) {
        printf("Failed to lock public screen.\n");
        return 1;
    }

    rp = &screen->RastPort;

    // Christmas tree parameters
    int treeX = WINDOW_WIDTH / 2;  // Center of the screen
    int treeY = 100;               // Top margin
    int treeSize = 50;             // Base size of the tree

    BOOL running = TRUE;
    while (running) {
        // Clear the screen area where the tree is drawn
        SetAPen(rp, 0);  // Black background
        RectFill(rp, 0, 0, WINDOW_WIDTH - 1, WINDOW_HEIGHT - 1);

        // Draw the tree
        drawTree(rp, treeX, treeY, treeSize);

        // Delay to create a flashing light effect
        Delay(50);

        // Change lights colors on each frame
        SetRGB4(&screen->ViewPort, 3, rand() % 16, rand() % 16, rand() % 16);

        // Add a basic exit condition (you can improve this further)
        // Currently, the program must be terminated manually.
    }

    // Unlock the public screen
    UnlockPubScreen(NULL, screen);

    return 0;
}
