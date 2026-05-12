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

void drawTree(struct RastPort *rp, int x, int y, int size) {
    // Draw the tree
    int height = size * 2;
    int width = size;
    int trunkHeight = size / 3;
    int trunkWidth = size / 4;

    // Triangle tree parts
    SetAPen(rp, 2);  // Green
    Move(rp, x, y);
    Draw(rp, x - width / 2, y + height);
    Draw(rp, x + width / 2, y + height);
    Draw(rp, x, y);

    // Trunk
    SetAPen(rp, 1);  // Brown
    Move(rp, x - trunkWidth / 2, y + height);
    Draw(rp, x - trunkWidth / 2, y + height + trunkHeight);
    Draw(rp, x + trunkWidth / 2, y + height + trunkHeight);
    Draw(rp, x + trunkWidth / 2, y + height);
    Draw(rp, x - trunkWidth / 2, y + height);

    // Lights
    SetAPen(rp, 3);  // Flashing lights (color cycle handled later)
    int i;
    for (i = 1; i < height; i += 20) {
        WritePixel(rp, x - rand() % width / 2, y + i);
        WritePixel(rp, x + rand() % width / 2, y + i);
    }
}

int main() {
    struct Screen *screen;
    struct RastPort *rp;

    if (!(screen = LockPubScreen(NULL))) {
        printf("Failed to lock public screen.\n");
        return 1;
    }

    rp = &screen->RastPort;

    // Draw the tree at the center of the screen
    int treeX = WINDOW_WIDTH / 2;
    int treeY = 100;
    int treeSize = 50;

    BOOL running = TRUE;
    while (running) {
        // Clear and redraw the tree with flashing lights
        SetAPen(rp, 0);  // Black background
        RectFill(rp, 0, 0, WINDOW_WIDTH - 1, WINDOW_HEIGHT - 1);

        drawTree(rp, treeX, treeY, treeSize);

        Delay(50);  // Flash delay

        // Cycle colors for lights
        SetRGB4(&screen->ViewPort, 3, rand() % 16, rand() % 16, rand() % 16);
    }

    UnlockPubScreen(NULL, screen);
    return 0;
}
