GGIMAGE
A mouse only image viewer. Start it, pick a folder, look at the images in it. Cancel closes it.

MOUSE
  Right click      next image (after the last comes the first)
  Left click       previous image
  Wheel            zoom in and out around the pointer
  Middle click     switch between lanczos3 and pixel perfect
  Left drag        move the image around when it is bigger than the window

SIZES
  Images open at their true size, one image pixel on one screen pixel, whatever Windows' display scaling is.
  Images too big for the screen open as big as a maximized window could show them.
  The window takes the size of the image and follows it when you zoom, up to the size of a maximized window.
  Drag its edge and it keeps your size until the next image. Maximized it stays maximized.
  It never gets smaller than 200 x 120, so there is always something to click on.

  lanczos3       four notches of the wheel double the size. 100% and the size that fits the screen are always
                 among the steps. When shrinking, the filter covers every source pixel, so nothing flickers.
  pixel perfect  whole steps only: 1x 2x 3x ... up to 64x, and 1/2 1/3 1/4 ... below that (every 2nd, 3rd,
                 4th pixel). Switching to it goes to the closest step. Big images open at the biggest 1/n that fits.

  The title bar reads like this: cat.png in holiday, image 3/120, 4000x3000, 35% lanczos3

FORMATS
  Everything Windows has a decoder for: png, jpg, bmp, gif, tiff, ico, dds, jxr, usually webp, and heic, avif
  or camera raw if the extension from the Store is installed. Files that can't be read are skipped.
  Animations show their first frame. Photos are turned upright. Transparency shows a checkerboard.
  Subfolders are not searched. Files are only read, never changed.

BUILD
  build.bat (Visual Studio Build Tools, or g++). Windows 10 or newer. Raw C++17 and Windows system libraries
  only, no Vulkan: images are resized on the CPU, so there is no limit from the graphics card's texture size.

  src\image.h      reads images, lists the folder, loads the neighbors ahead
  src\resample.h   lanczos3 and pixel perfect drawing
  src\app.h        window, zoom steps, mouse
  src\main.cpp     starts it
  tests\test.cpp   self test on a hidden window, build.bat runs it when obj\autotest exists
