#ifndef SCREENSHOT_H
#define SCREENSHOT_H


struct sFileName;

// Screenshot writer (0x4bb1b0 - 0x4bb630): copies the front buffer into "<dir>\PhotoNNN.bmp".
// The names are guesses.

void FUN_004bb1f0(const sFileName* p_dir); // set the photo directory and enable screenshots
void FUN_004bb210();                       // take a screenshot

// Window rectangle helpers GetWindowWidth - GetWindowTop: window.h.

#endif // SCREENSHOT_H
