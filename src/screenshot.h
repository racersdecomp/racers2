#ifndef SCREENSHOT_H
#define SCREENSHOT_H

#include "file.h"
#include "name.h"
#include "window.h"

// Screenshot writer (0x4bb1b0 - 0x4bb630): copies the front buffer into "<dir>\PhotoNNN.bmp".
// The names are guesses.

void FUN_004bb1f0(const sFileName* p_dir); // set the photo directory and enable screenshots
void FUN_004bb210();                       // take a screenshot

// Window rectangle helpers FUN_004b4b80 - FUN_004b4c00: window.h.

#endif // SCREENSHOT_H
