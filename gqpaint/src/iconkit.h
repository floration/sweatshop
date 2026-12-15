#pragma once
// 200 extra 16x16 icons in the toolbox style, written in a tiny drawing language so they stay editable.
// Commands (space separated, args by comma, colour letter last; coordinates 0..15):
//   f x,y,w,h,c fill rect   r x,y,w,h,c rect outline   l x0,y0,x1,y1,c line   p x,y,c pixel
//   o cx,cy,r,c circle      O cx,cy,r,c filled circle   e x0,y0,x1,y1,c ellipse in box   E filled ellipse
//   t x0,y0,x1,y1,x2,y2,c filled triangle   P x0,y0,...,c closed outline   Q x0,y0,...,c open polyline
//   F x,y,c flood fill (skipped if it would leak to the border)   C cx,cy,r clear outside a circle
//   d x0,y0,x1,y1 dotted line   D x,y,w,h dotted rect.   Colour '.' = transparent.
#include "ui.h"

struct IconDef { const char* name; const char* cmds; };
#define PAGE "P3,1,9,1,12,4,12,14,3,14,k l9,1,9,4,k l9,4,12,4,k F5,8,w "
#define HEART "O5,5,4,R O10,5,4,R t1,6,14,6,8,14,R O5,5,3,r O10,5,3,r t2,6,13,6,8,13,r p4,4,w "
#define LAYERS "P8,2,14,5,8,8,2,5,k F8,5,c l2,8,8,11,k l8,11,14,8,k l2,11,8,14,k l8,14,14,11,k "
#define SPEAKER "f2,6,3,4,g r2,6,3,4,k P5,6,9,2,9,13,5,9,k F7,8,g "
static const IconDef ICONS200[] = {
    { "New", PAGE },
    { "Open", "f1,3,5,2,Y r1,3,5,2,k f1,5,13,9,Y r1,5,13,9,k P3,8,15,8,13,14,1,14,k F8,11,y" },
    { "Save", "f1,1,14,14,n r1,1,14,14,k f4,1,7,5,G r4,1,7,5,k f8,2,2,3,n f3,9,10,6,w r3,9,10,6,k l5,11,10,11,g l5,13,10,13,g" },
    { "Save All", "f0,3,11,11,n r0,3,11,11,k f4,0,11,11,n r4,0,11,11,k f7,0,5,4,G r7,0,5,4,k f6,6,7,5,w r6,6,7,5,k" },
    { "Print", "f4,2,8,4,w r4,2,8,4,k f2,6,12,6,G r2,6,12,6,k f4,10,8,4,w r4,10,8,4,k l5,12,10,12,k p12,8,e" },
    { "Print Preview", PAGE "O10,10,3,w o10,10,3,k l12,12,14,14,k l13,12,15,14,k" },
    { "Close", "l3,3,12,12,r l4,3,13,12,r l12,3,3,12,r l13,3,4,12,r" },
    { "OK", "l2,8,6,12,E l3,8,7,12,E l6,12,13,3,E l7,12,14,3,E" },
    { "Info", "O8,8,6,b o8,8,6,n f7,4,2,2,w f7,7,2,5,w" },
    { "Warning", "t8,1,1,14,15,14,y P8,1,1,14,15,14,k f7,5,2,5,k f7,11,2,2,k" },
    { "Error", "O8,8,6,r o8,8,6,R l5,5,10,10,w l6,5,11,10,w l10,5,5,10,w l11,5,6,10,w" },
    { "Help", "O8,8,6,y o8,8,6,k Q6,5,7,4,9,4,10,5,10,6,8,8,8,9,k p8,11,k" },
    { "Cut", "o4,12,2,k o11,12,2,k l5,10,11,1,x l10,10,4,1,x" },
    { "Copy", "f1,1,8,10,w r1,1,8,10,k f6,5,8,10,w r6,5,8,10,k l8,8,12,8,g l8,10,12,10,g l8,12,12,12,g" },
    { "Paste", "f3,2,10,13,B r3,2,10,13,k f5,5,6,8,w r5,5,6,8,k f5,1,6,3,G r5,1,6,3,k" },
    { "Undo", "l4,5,10,5,k l10,5,12,7,k l12,7,12,10,k l12,10,10,12,k l10,12,7,12,k t1,5,5,2,5,8,k" },
    { "Redo", "l11,5,5,5,k l5,5,3,7,k l3,7,3,10,k l3,10,5,12,k l5,12,8,12,k t14,5,10,2,10,8,k" },
    { "Zoom In", "O6,6,4,w o6,6,4,k f4,6,5,1,k f6,4,1,5,k l9,9,13,13,k l10,9,14,13,k" },
    { "Zoom Out", "O6,6,4,w o6,6,4,k f4,6,5,1,k l9,9,13,13,k l10,9,14,13,k" },
    { "Pan", "f4,6,8,7,s r4,6,8,7,k f4,2,2,5,s r4,2,2,5,k f6,1,2,6,s r6,1,2,6,k f8,2,2,5,s r8,2,2,5,k f10,4,2,4,s r10,4,2,4,k" },
    { "Crop", "f3,1,2,12,k f3,11,12,2,k f1,3,12,2,k f11,3,2,12,k" },
    { "Resize", "r2,2,12,12,g l5,10,10,5,k f8,5,3,1,k f10,5,1,3,k f5,8,1,3,k f5,10,3,1,k" },
    { "Rotate", "o8,8,5,k f10,2,5,4,. t9,1,14,3,9,6,k" },
    { "Flip Horizontal", "t1,8,6,3,6,13,k t14,8,9,3,9,13,w P14,8,9,3,9,13,k d7,1,7,14" },
    { "Flip Vertical", "t8,1,3,6,13,6,k t8,14,3,9,13,9,w P8,14,3,9,13,9,k d1,7,14,7" },
    { "Layers", LAYERS },
    { "New Layer", LAYERS "f12,0,1,5,E f10,2,5,1,E" },
    { "Delete", "f4,4,8,10,G r4,4,8,10,k f3,2,10,2,g r3,2,10,2,k f6,1,4,1,k l6,6,6,12,k l8,6,8,12,k l10,6,10,12,k" },
    { "Show", "e1,4,14,11,k F8,7,w O8,7,2,k p7,6,w" },
    { "Hide", "l2,7,5,9,k l5,9,10,9,k l10,9,13,7,k l4,10,3,12,k l8,10,8,12,k l11,10,12,12,k" },
    { "Lock", "e4,1,11,11,k f3,7,10,8,y r3,7,10,8,k f8,10,1,3,k" },
    { "Unlock", "e7,0,14,8,k f3,7,10,8,y r3,7,10,8,k f8,10,1,3,k" },
    { "Grid", "f1,1,14,14,w r1,1,14,14,k l1,5,14,5,g l1,10,14,10,g l5,1,5,14,g l10,1,10,14,g" },
    { "Ruler", "f1,5,14,6,z r1,5,14,6,k l3,5,3,7,k l5,5,5,8,k l7,5,7,7,k l9,5,9,8,k l11,5,11,7,k l13,5,13,8,k" },
    { "Palette", "E1,2,14,13,s e1,2,14,13,k O4,6,1,r O8,4,1,b O11,7,1,e O5,10,1,y E9,9,12,12,. e9,9,12,12,k" },
    { "Swap Colors", "f1,1,9,9,k f6,6,9,9,w r6,6,9,9,k Q11,1,14,1,14,4,k p13,0,k p13,2,k Q1,11,1,14,4,14,k p0,13,k p2,13,k" },
    { "Color Wheel", "f2,2,6,6,r f8,2,6,6,y f8,8,6,6,b f2,8,6,6,e C8,8,6 o8,8,6,k" },
    { "Paint Can", "f3,5,10,10,G r3,5,10,10,k E3,3,12,7,b e3,3,12,7,k f4,9,8,3,u" },
    { "Roller", "f2,2,11,4,y r2,2,11,4,k Q13,4,14,4,14,8,8,8,8,10,k f7,10,3,5,B r7,10,3,5,k" },
    { "Spray Paint", "f5,6,6,9,r r5,6,6,9,k f6,3,4,3,G r6,3,4,3,k p2,2,g p1,4,g p3,4,g p2,6,g" },
    { "Crayon", "P11,1,14,4,5,13,2,10,k F8,7,r l2,10,1,14,k l5,13,1,14,k l4,9,7,12,k l9,4,12,7,k" },
    { "Paint Tube", "P2,6,11,6,13,8,11,10,2,10,k F6,8,G l2,6,2,10,x f13,7,2,3,x p15,8,r" },
    { "Smudge", "E5,1,10,8,s e5,1,10,8,k f6,5,4,11,s l5,5,5,15,k l10,5,10,15,k e6,2,9,5,q l11,9,14,6,g l12,11,15,8,g" },
    { "Blur", "E3,6,12,14,u e3,6,12,14,k t7,1,4,8,11,8,u l7,1,4,8,k l8,1,11,8,k p6,9,w" },
    { "Sharpen", "t8,2,2,13,13,13,b P8,2,2,13,13,13,k" },
    { "Lasso", "e2,1,13,9,B e3,2,12,8,B Q6,9,5,12,7,14,B" },
    { "Magic Wand", "l2,14,9,7,k l3,14,10,7,k l1,13,8,6,k l9,7,11,5,w l10,7,12,5,w l13,0,13,4,y l11,2,15,2,y p8,1,y p14,7,y" },
    { "Move", "l8,1,8,14,k l1,8,14,8,k t8,0,6,2,10,2,k t8,15,6,13,10,13,k t0,8,2,6,2,10,k t15,8,13,6,13,10,k" },
    { "Text Box", "D1,3,14,10 f4,5,8,1,k f7,5,2,7,k" },
    { "Font", "l1,13,5,2,k l2,13,6,2,k l5,2,9,13,k l6,2,10,13,k f3,9,5,1,k e10,8,14,13,b l14,8,14,13,b" },
    { "Bold", "f3,2,2,12,k f3,2,7,2,k f3,7,7,2,k f3,12,8,2,k f9,3,2,4,k f10,9,2,4,k" },
    { "Italic", "f6,2,6,1,k f3,13,6,1,k l9,3,6,12,k l10,3,7,12,k" },
    { "Underline", "f3,2,2,8,k f10,2,2,8,k f4,9,7,2,k f2,13,11,1,k" },
    { "Align Left", "f1,2,14,1,k f1,5,9,1,k f1,8,14,1,k f1,11,9,1,k f1,14,12,1,k" },
    { "Align Center", "f1,2,14,1,k f4,5,8,1,k f1,8,14,1,k f4,11,8,1,k f2,14,12,1,k" },
    { "Align Right", "f1,2,14,1,k f6,5,9,1,k f1,8,14,1,k f6,11,9,1,k f3,14,12,1,k" },
    { "List", "f1,2,2,2,b f5,2,10,1,k f1,7,2,2,b f5,7,10,1,k f1,12,2,2,b f5,12,10,1,k" },
    { "Star", "P8,1,10,6,15,6,11,9,13,14,8,11,3,14,5,9,1,6,6,6,k F8,8,y" },
    { "Heart", HEART },
    { "Triangle", "t8,2,1,14,14,14,g P8,2,1,14,14,14,k" },
    { "Hexagon", "P5,1,10,1,14,8,10,14,5,14,1,8,k F8,8,e" },
    { "Diamond", "P8,1,14,8,8,14,1,8,k F8,8,c" },
    { "Arrow Shape", "P1,5,8,5,8,1,14,8,8,14,8,10,1,10,k F5,8,o" },
    { "Pentagon", "P8,1,14,6,12,14,4,14,1,6,k F8,8,m" },
    { "Cross Shape", "P5,1,10,1,10,5,14,5,14,10,10,10,10,14,5,14,5,10,1,10,1,5,5,5,k F8,8,r" },
    { "Moon", "O7,8,6,k O7,8,5,z o10,6,6,k C7,8,6 O10,6,5,." },
    { "Cloud", "O5,9,4,k O9,7,5,k O12,10,4,k f3,10,11,4,k O5,9,3,w O9,7,4,w O12,10,3,w f4,10,9,3,w" },
    { "Lightning", "P9,0,3,8,7,8,5,15,13,6,9,6,11,0,k F7,7,y" },
    { "Cube", "P2,5,8,2,14,5,14,11,8,14,2,11,k l2,5,8,8,k l8,8,14,5,k l8,8,8,14,k F8,5,a F5,10,u F11,10,b" },
    { "Cylinder", "E2,9,13,14,u e2,9,13,14,k f2,3,12,9,u l2,3,2,11,k l13,3,13,11,k E2,1,13,5,a e2,1,13,5,k" },
    { "Cone", "E2,10,13,14,o e2,10,13,14,k t8,1,2,12,13,12,o l8,1,2,12,k l8,1,13,12,k" },
    { "Sphere", "O8,8,6,b O7,7,4,u O6,6,2,a p5,5,w o8,8,6,k" },
    { "Pyramid", "t8,1,1,13,9,15,Y t8,1,9,15,15,11,y P8,1,1,13,9,15,15,11,k l8,1,9,15,k" },
    { "Donut", "O8,8,6,s O8,8,5,p O8,8,2,. o8,8,6,k o8,8,2,k p5,5,y p10,6,c p6,11,e" },
    { "Bezier Curve", "Q1,13,4,7,9,5,14,2,k l4,7,1,3,g l9,5,12,9,g f0,2,3,3,w r0,2,3,3,k f11,8,3,3,w r11,8,3,3,k f3,6,3,3,k f8,4,3,3,k" },
    { "Pen", "P8,1,13,8,10,14,6,14,3,8,k F8,8,x l8,4,8,9,w p8,10,w" },
    { "Anchor Points", "D2,2,12,12 f1,1,3,3,b f12,1,3,3,b f1,12,3,3,b f12,12,3,3,b" },
    { "Dashed Line", "l1,14,3,12,k l5,10,7,8,k l9,6,11,4,k l13,2,14,1,k" },
    { "Line Width", "f1,2,14,1,k f1,5,14,2,k f1,9,14,3,k f1,13,14,3,k" },
    { "Stroke", "r1,1,14,14,k r2,2,12,12,o r3,3,10,10,o r4,4,8,8,k" },
    { "Arrow Up", "P8,1,2,7,6,7,6,14,10,14,10,7,14,7,k F8,8,b" },
    { "Arrow Down", "P8,14,2,8,6,8,6,1,10,1,10,8,14,8,k F8,6,b" },
    { "Arrow Left", "P1,8,7,2,7,6,14,6,14,10,7,10,7,14,k F9,8,b" },
    { "Arrow Right", "P14,8,8,2,8,6,1,6,1,10,8,10,8,14,k F6,8,b" },
    { "Arrow Diagonal", "l3,12,12,3,k l3,13,13,3,k t14,1,8,2,13,7,k" },
    { "Both Ways", "P1,8,5,4,5,6,10,6,10,4,14,8,10,12,10,10,5,10,5,12,k F8,8,e" },
    { "Refresh", "o8,8,5,E o8,8,4,E f9,2,6,4,. t15,4,10,1,11,7,E" },
    { "Download", "f7,1,2,8,b t8,12,3,7,13,7,b Q1,10,1,14,14,14,14,10,k" },
    { "Upload", "f7,5,2,8,b t8,1,3,6,13,6,b Q1,10,1,14,14,14,14,10,k" },
    { "Expand", "Q1,5,1,1,5,1,k l1,1,5,5,k Q10,1,14,1,14,5,k l14,1,10,5,k Q1,10,1,14,5,14,k l1,14,5,10,k Q14,10,14,14,10,14,k l14,14,10,10,k" },
    { "Collapse", "Q5,1,5,5,1,5,k l1,1,5,5,k Q10,1,10,5,14,5,k l14,1,10,5,k Q1,10,5,10,5,14,k l1,14,5,10,k Q14,10,10,10,10,14,k l14,14,10,10,k" },
    { "Return", "f12,2,2,8,k f4,8,9,2,k t1,9,5,5,5,13,k" },
    { "Play", "t4,2,4,13,13,8,e P4,2,4,13,13,8,k" },
    { "Pause", "f3,2,4,12,b r3,2,4,12,k f9,2,4,12,b r9,2,4,12,k" },
    { "Stop", "f3,3,10,10,r r3,3,10,10,k" },
    { "Record", "O8,8,5,r o8,8,5,R p6,6,w" },
    { "Fast Forward", "t1,3,1,13,8,8,k t8,3,8,13,15,8,k" },
    { "Rewind", "t14,3,14,13,7,8,k t7,3,7,13,0,8,k" },
    { "Sound", SPEAKER "Q11,5,12,7,12,9,11,10,k Q13,3,14,6,14,10,13,12,k" },
    { "Mute", SPEAKER "l11,6,14,9,r l14,6,11,9,r" },
    { "Music", "E1,10,6,14,k f5,2,2,11,k l7,2,11,6,k l7,3,11,7,k" },
    { "Film", "f1,2,14,12,x f3,5,10,6,u r3,5,10,6,k p2,3,w p5,3,w p8,3,w p11,3,w p13,3,w p2,12,w p5,12,w p8,12,w p11,12,w p13,12,w" },
    { "Home", "t8,1,1,8,15,8,r P8,1,1,8,15,8,k f3,8,10,7,z r3,8,10,7,k f7,10,3,5,B r7,10,3,5,k f4,10,2,2,u r4,10,2,2,k" },
    { "Settings", "f7,1,3,14,g f1,7,14,3,g l3,3,12,12,g l3,4,12,13,g l12,3,3,12,g l12,4,3,13,g O8,8,5,g o8,8,5,k O8,8,2,. o8,8,2,k" },
    { "Wrench", "l4,11,11,4,x l5,11,12,4,x l4,12,11,5,x O12,3,3,x O13,2,1,. O3,12,2,x" },
    { "Hammer", "f2,2,9,4,x r2,2,9,4,k f7,6,2,9,B r7,6,2,9,k" },
    { "Key", "O4,8,3,y o4,8,3,Y O4,8,1,. f7,7,8,2,y r7,7,8,2,Y f11,9,1,2,Y f13,9,1,3,Y" },
    { "Idea", "O8,6,5,z o8,6,5,k f6,11,4,3,G r6,11,4,3,k l6,12,9,12,g p7,14,k p8,14,k l7,4,8,7,Y" },
    { "Clock", "O8,8,6,w o8,8,6,k l8,8,8,4,k l8,8,11,8,k p8,2,k p14,8,k p8,14,k p2,8,k" },
    { "Hourglass", "f2,1,12,1,B f2,14,12,1,B P3,2,12,2,8,7,8,8,12,13,3,13,7,8,7,7,k F8,11,y F8,4,z" },
    { "Calendar", "f1,2,14,13,w r1,2,14,13,k f1,2,14,3,r r1,2,14,3,k f4,0,1,3,k f11,0,1,3,k p4,8,k p7,8,k p10,8,k p4,11,k p7,11,k p10,11,r" },
    { "Mail", "f1,3,14,10,w r1,3,14,10,k l1,3,8,9,k l14,3,8,9,k" },
    { "Phone", "f2,8,12,6,r r2,8,12,6,k E1,2,14,7,r e1,2,14,7,k O8,10,2,w o8,10,2,k" },
    { "Camera", "f1,4,14,10,x r1,4,14,10,k f4,2,4,2,x O8,9,3,g o8,9,3,k O8,9,1,c f11,5,2,1,y" },
    { "Monitor", "f1,1,14,10,G r1,1,14,10,k f3,3,10,6,n f7,11,2,2,g f4,13,8,2,g r4,13,8,2,k p4,4,c" },
    { "Keyboard", "f0,4,16,8,G r0,4,16,8,k f2,6,2,1,k f5,6,2,1,k f8,6,2,1,k f11,6,2,1,k f2,8,2,1,k f5,8,2,1,k f8,8,2,1,k f11,8,2,1,k f4,10,8,1,k" },
    { "Mouse", "E4,2,11,14,w e4,2,11,14,k l4,7,11,7,k l8,2,8,7,k Q8,2,8,0,10,0,k" },
    { "Battery", "f1,4,12,8,w r1,4,12,8,k f13,6,2,4,k f3,6,6,4,e" },
    { "Plug", "f4,4,8,6,G r4,4,8,6,k f5,1,2,3,x f9,1,2,3,x f7,10,2,5,k" },
    { "Magnet", "E2,5,13,14,r f2,1,4,9,r f10,1,4,9,r E6,8,9,11,. f6,1,4,8,. f2,1,4,2,G f10,1,4,2,G" },
    { "Flag", "f2,1,1,14,x f3,1,10,7,r Q3,1,12,1,12,8,3,8,k" },
    { "Map Pin", "O8,6,5,r o8,6,5,R t4,9,12,9,8,15,r l4,9,8,15,R l12,9,8,15,R O8,6,2,w" },
    { "Globe", "O8,8,6,b f3,4,4,4,e f9,8,4,4,e f5,11,3,2,e C8,8,6 o8,8,6,k l2,8,14,8,n e5,2,10,14,n" },
    { "Bell", "O8,6,4,y t3,12,13,12,8,4,y f4,6,8,6,y f2,11,12,2,y r2,11,12,2,k O8,14,1,k l4,6,3,11,k l12,6,13,11,k Q4,6,5,3,8,2,11,3,12,6,k" },
    { "Book", "f2,1,11,14,b r2,1,11,14,k f2,1,2,14,n f13,2,1,13,w l13,2,13,14,k f6,4,5,1,w f6,6,5,1,w" },
    { "Bookmark", "P4,1,12,1,12,14,8,10,4,14,k F8,5,r" },
    { "Trophy", "f4,1,8,6,y E4,3,11,10,y Q4,2,1,2,1,5,4,7,Y Q11,2,14,2,14,5,11,7,Y f7,10,2,3,Y f4,13,8,2,B" },
    { "Gift", "f2,6,12,9,r r2,6,12,9,k f1,4,14,3,r r1,4,14,3,k f7,4,2,11,y e3,1,7,4,y e8,1,12,4,y" },
    { "Cart", "Q0,2,3,2,5,10,13,10,14,4,4,4,k O6,13,1,k O12,13,1,k l4,7,13,7,k" },
    { "Coin", "O8,8,6,y o8,8,6,Y o8,8,4,Y l8,5,8,11,Y" },
    { "Gem", "P4,2,12,2,15,6,8,14,1,6,k l1,6,15,6,k l6,2,4,6,k l10,2,12,6,k l4,6,8,14,k l12,6,8,14,k F8,4,a F8,9,c F3,7,u F13,7,C" },
    { "Crown", "P1,13,1,4,5,8,8,2,11,8,15,4,15,13,k F8,10,y f1,12,15,2,Y p8,5,r p4,10,b p12,10,b" },
    { "Sword", "l5,10,14,1,q l6,10,14,2,g l5,9,13,1,q l2,9,6,13,Y l3,9,7,13,Y l1,14,4,11,B l2,14,4,12,B" },
    { "Shield", "P2,2,14,2,14,8,8,14,2,8,k F8,6,b l8,3,8,13,y l3,6,13,6,y" },
    { "Potion", "E2,6,13,14,v e2,6,13,14,k f6,2,4,5,a r6,2,4,5,k f5,1,6,1,B p5,9,w" },
    { "Skull", "O8,7,6,w o8,7,6,k f5,11,6,4,w r5,11,6,4,k O5,7,1,k O11,7,1,k p8,10,k l7,12,7,14,k l9,12,9,14,k" },
    { "Ghost", "O8,6,5,w f3,6,11,8,w p3,13,. p6,13,. p9,13,. p12,13,. o8,6,5,k l3,6,3,12,k l13,6,13,12,k O6,6,1,k O10,6,1,k" },
    { "Rocket", "E5,1,10,13,w e5,1,10,13,k t5,9,2,14,5,14,r t10,9,13,14,10,14,r O8,6,1,u t6,13,10,13,8,15,o" },
    { "Anchor", "O8,2,1,k f7,3,2,10,k f4,5,8,1,k Q2,9,3,12,6,14,10,14,13,12,14,9,k" },
    { "Umbrella", "O8,8,7,r f0,8,16,8,. f7,8,1,6,x Q7,13,6,14,5,13,x" },
    { "Coffee", "f3,5,8,9,w r3,5,8,9,k Q11,7,13,7,13,10,11,10,k l5,1,5,3,g l8,1,8,3,g f4,6,6,2,B" },
    { "Pizza", "t1,2,14,2,8,14,y P1,2,14,2,8,14,k f1,1,14,2,o O5,5,1,r O10,5,1,r O8,9,1,r" },
    { "Apple", "O5,9,4,r O10,9,4,r f6,10,4,5,r l8,1,8,5,B E9,2,13,4,e" },
    { "Cherry", "O4,11,3,r O11,11,3,r Q4,8,7,2,11,8,E p4,10,w p11,10,w" },
    { "Carrot", "t3,4,13,4,8,15,o P3,4,13,4,8,15,k l5,7,7,7,Y l7,10,9,10,Y l8,4,6,0,e l8,4,8,0,e l8,4,10,0,e" },
    { "Mushroom", "E1,2,14,12,r e1,2,14,12,k f1,8,14,5,. l1,7,14,7,k f5,8,6,7,z r5,8,6,7,k O5,5,1,w O10,4,1,w O8,6,1,w" },
    { "Cake", "f2,7,12,7,h r2,7,12,7,k f3,8,10,2,w l2,10,13,10,r f7,3,1,4,b p7,2,o p7,1,y" },
    { "Ice Cream", "t4,7,12,7,8,15,o P4,7,12,7,8,15,k O8,5,4,h o8,5,4,k p7,3,w" },
    { "Fish", "E2,4,11,12,o e2,4,11,12,k t10,8,15,4,15,12,o P10,8,15,4,15,12,k O5,7,1,k" },
    { "Cat", "t2,1,2,7,7,4,o t14,1,14,7,9,4,o O8,9,6,o p5,8,k p11,8,k p8,10,p l6,12,8,11,k l10,12,8,11,k" },
    { "Ladybug", "O8,9,6,r f7,3,2,12,k O8,4,3,k O5,8,1,k O11,8,1,k O5,12,1,k O11,12,1,k" },
    { "Paw", "O8,11,3,x O3,7,2,x O6,3,2,x O10,3,2,x O13,7,2,x" },
    { "Leaf", "P2,14,3,7,8,2,14,1,13,8,8,13,k F8,8,e l2,14,11,4,E" },
    { "Tree", "O8,6,5,e o8,6,5,E f7,10,2,5,B" },
    { "Flower", "f7,10,2,6,E O8,4,2,p O4,8,2,p O12,8,2,p O8,12,2,p O8,8,2,y" },
    { "Cactus", "f6,2,4,13,e r6,2,4,13,E Q6,9,3,9,3,5,E Q10,7,13,7,13,4,E f2,14,12,1,y" },
    { "Sun", "O8,8,3,y o8,8,3,o l8,0,8,3,o l8,13,8,15,o l0,8,3,8,o l13,8,15,8,o l2,2,4,4,o l12,12,14,14,o l14,2,12,4,o l2,14,4,12,o" },
    { "Night", "f0,0,16,16,n O7,8,5,z O9,6,4,n p13,3,w p2,2,w p12,12,w" },
    { "Snowflake", "l8,1,8,15,u l1,8,15,8,u l3,3,13,13,u l13,3,3,13,u l6,1,8,3,u l10,1,8,3,u l6,15,8,13,u l10,15,8,13,u" },
    { "Raindrop", "t8,1,4,9,12,9,b O8,10,4,b p6,10,w p6,9,u" },
    { "Flame", "O8,10,4,r t8,0,4,10,12,10,r O8,11,2,y t8,6,6,11,10,11,y" },
    { "Rainbow", "o8,14,7,r o8,14,6,o o8,14,5,y o8,14,4,e o8,14,3,b o8,14,2,m" },
    { "Mountain", "t6,3,0,14,12,14,g t11,6,6,14,15,14,x t6,3,4,6,8,6,w" },
    { "Wave", "Q0,8,2,6,4,6,6,8,8,10,10,10,12,8,14,6,15,6,b Q0,11,2,9,4,9,6,11,8,13,10,13,12,11,14,9,15,9,b f0,14,16,2,u" },
    { "Snowman", "O8,11,4,w o8,11,4,k O8,4,3,w o8,4,3,k p7,3,k p9,3,k p8,5,o p8,10,k p8,12,k" },
    { "Smiley", "O8,8,6,y o8,8,6,k f6,5,1,2,k f10,5,1,2,k Q5,10,6,11,10,11,11,10,k" },
    { "Sad", "O8,8,6,y o8,8,6,k f6,5,1,2,k f10,5,1,2,k Q5,12,6,11,10,11,11,12,k" },
    { "Robot", "f3,4,10,9,G r3,4,10,9,k f5,6,2,2,r f9,6,2,2,r f5,10,6,1,k l8,1,8,4,k p8,1,r" },
    { "Alien", "E3,1,12,12,e e3,1,12,12,E E4,5,7,8,k E9,5,12,8,k l7,10,9,10,E" },
    { "Broken Heart", HEART "Q8,3,7,6,9,8,7,11,8,13,w" },
    { "Headphones", "Q2,10,2,6,4,3,8,2,12,3,14,6,14,10,k f1,9,3,5,x f12,9,3,5,x" },
    { "Gamepad", "E0,4,15,12,x l2,8,6,8,w l4,6,4,10,w p11,7,r p13,9,b p11,9,y p13,7,e" },
    { "Dice", "f2,2,12,12,w r2,2,12,12,k O5,5,1,k O11,5,1,k O8,8,1,k O5,11,1,k O11,11,1,k" },
    { "Puzzle", "f2,4,10,10,e r2,4,10,10,k O7,3,2,e O12,9,2,e" },
    { "Pawn", "O8,4,2,x E5,6,10,8,x t8,6,5,12,11,12,x f3,12,10,3,x" },
    { "Ball", "O8,8,6,w o8,8,6,k P8,5,11,7,10,10,6,10,5,7,k F8,8,k" },
    { "Balloon", "E3,1,12,11,r e3,1,12,11,R p6,4,w p6,5,w t8,11,7,13,9,13,R Q8,13,7,15,k" },
    { "Kite", "P8,0,13,5,8,12,3,5,k F8,3,y F8,8,r l3,5,13,5,k l8,0,8,12,k Q8,12,6,14,9,15,k" },
    { "Paperclip", "Q5,12,5,3,6,2,8,2,9,3,9,11,8,12,7,11,7,5,g Q5,12,6,14,10,14,11,13,11,4,g" },
    { "Pushpin", "O8,5,4,r f6,8,4,2,r l8,10,8,15,k p7,3,w" },
    { "Compass", "O8,2,1,k l8,3,3,14,g l8,3,13,14,g l4,9,12,9,k" },
    { "Protractor", "O8,13,6,a f0,14,16,2,. o8,13,6,k f0,14,16,2,. l2,13,14,13,k l8,13,8,8,k" },
    { "Set Square", "P2,2,2,14,14,14,k P5,7,5,11,9,11,k F3,13,a" },
    { "Big Brush", "f10,1,4,5,B l9,6,13,6,k f7,6,5,3,g Q7,9,6,13,8,14,11,12,11,9,k F9,11,b" },
    { "Sponge", "f2,5,12,8,y r2,5,12,8,k p4,7,Y p8,8,Y p11,7,Y p5,10,Y p10,11,Y f2,3,12,2,e r2,3,12,2,k" },
    { "Bucket", "P2,4,14,4,12,14,4,14,k F8,9,G Q2,4,4,0,12,0,14,4,k f3,5,10,2,u" },
    { "Ink", "f3,6,10,9,n r3,6,10,9,k f5,2,6,4,x r5,2,6,4,k f5,9,6,3,w" },
    { "Feather", "E6,1,14,9,w e6,1,14,9,k l14,1,2,14,k" },
    { "Easel", "l4,1,1,15,B l11,1,14,15,B l8,1,8,15,B f3,3,10,8,w r3,3,10,8,k f5,5,3,3,b f8,6,3,3,r" },
    { "Frame", "f0,1,16,14,Y f2,3,12,10,u r0,1,16,14,B r2,3,12,10,B t3,12,7,7,11,12,e O11,5,1,y" },
    { "Picture", "f1,2,14,12,u r1,2,14,12,k t2,12,6,6,10,12,E t7,12,10,8,13,12,e O11,5,1,y" },
    { "Gallery", "f4,1,11,9,w r4,1,11,9,k f1,5,11,9,u r1,5,11,9,k t2,13,5,9,8,13,E O9,7,1,y" },
    { "Sparkles", "l5,1,5,9,y l1,5,9,5,y l4,4,6,6,z l6,4,4,6,z l12,9,12,15,o l9,12,15,12,o p12,3,y p13,2,y" },
    { "Magic Hat", "f4,2,8,10,k f1,11,14,2,k f4,8,8,2,r O13,3,1,y p2,5,y" },
    { "Crystal Ball", "O8,7,5,v o8,7,5,k O6,5,1,h f3,12,10,3,B r3,12,10,3,k" },
    { "Contrast", "O8,8,6,w f8,1,7,14,k C8,8,6 o8,8,6,k" },
    { "Brightness", "O8,8,3,w o8,8,3,k f8,1,1,2,k f8,13,1,2,k f1,8,2,1,k f13,8,2,1,k p3,3,k p13,3,k p3,13,k p13,13,k" },
    { "Invert", "f1,1,14,14,w f8,1,7,14,k r1,1,14,14,k O8,8,3,r" },
    { "Mosaic", "f1,1,5,5,r f6,1,5,5,o f11,1,4,5,y f1,6,5,5,e f6,6,5,5,c f11,6,4,5,b f1,11,5,4,m f6,11,5,4,p f11,11,4,4,u r1,1,14,14,k" },
    { "Transparency", "f1,1,14,14,w f1,1,4,4,G f9,1,4,4,G f5,5,4,4,G f13,5,2,4,G f1,9,4,4,G f9,9,4,4,G f5,13,4,2,G f13,13,2,2,G r1,1,14,14,k" },
};
static const int NICONS200 = (int)(sizeof ICONS200 / sizeof ICONS200[0]);
static_assert(sizeof ICONS200 / sizeof ICONS200[0] == 200, "there should be exactly 200 icons");

static u32 kitColor(char ch) {
    switch (ch) {
    case 'u': return HEX(0x80C0FF); case 'z': return HEX(0xFFFF80); case 'x': return HEX(0x404040); case 'q': return HEX(0xE0E0E0);
    case 'a': return HEX(0xC0FFFF); case 'v': return HEX(0x8000FF); case 'h': return HEX(0xFFC0E0);
    }
    return iconColor(ch);
}
// render one icon into 16x16 RGBA (0 = transparent)
static void renderIcon(const char* src, u32* px) {
    memset(px, 0, 16 * 16 * 4);
    auto put = [&](int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < 16 && y < 16) px[y * 16 + x] = c; };
    auto line = [&](int x0, int y0, int x1, int y1, u32 c, bool dots) {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
        for (int i = 0;; i++) { if (!dots || !((x0 + y0) & 1)) put(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
    };
    auto inCircle = [](int x, int y, int cx, int cy, int r) { int dx = x - cx, dy = y - cy; return dx * dx + dy * dy <= r * r + r * 4 / 5; };
    auto inEllipse = [](int x, int y, int x0, int y0, int x1, int y1) { float cx = (x0 + x1) / 2.f, cy = (y0 + y1) / 2.f, rx = (x1 - x0) / 2.f + .5f, ry = (y1 - y0) / 2.f + .5f, dx = (x - cx) / rx, dy = (y - cy) / ry; return dx * dx + dy * dy <= 1.f; };
    std::string s = src; size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && s[i] == ' ') i++; if (i >= s.size()) break;
        size_t e = s.find(' ', i); if (e == std::string::npos) e = s.size();
        std::string tok = s.substr(i, e - i); i = e;
        char cmd = tok[0]; std::vector<int> a; u32 col = HEX(0); bool hasCol = false;
        size_t k = 1;
        while (k <= tok.size()) {
            size_t c = tok.find(',', k); if (c == std::string::npos) c = tok.size();
            std::string arg = tok.substr(k, c - k);
            if (!arg.empty()) { if ((arg[0] >= '0' && arg[0] <= '9') || arg[0] == '-') a.push_back(atoi(arg.c_str())); else { col = arg[0] == '.' ? 0 : kitColor(arg[0]); hasCol = true; } }
            k = c + 1;
        }
        (void)hasCol;
        auto A = [&](size_t n) { return n < a.size() ? a[n] : 0; };
        switch (cmd) {
        case 'f': for (int y = A(1); y < A(1) + A(3); y++) for (int x = A(0); x < A(0) + A(2); x++) put(x, y, col); break;
        case 'r': line(A(0), A(1), A(0) + A(2) - 1, A(1), col, false); line(A(0), A(1) + A(3) - 1, A(0) + A(2) - 1, A(1) + A(3) - 1, col, false);
                  line(A(0), A(1), A(0), A(1) + A(3) - 1, col, false); line(A(0) + A(2) - 1, A(1), A(0) + A(2) - 1, A(1) + A(3) - 1, col, false); break;
        case 'l': line(A(0), A(1), A(2), A(3), col, false); break;
        case 'd': line(A(0), A(1), A(2), A(3), HEX(0), true); break;
        case 'D': line(A(0), A(1), A(0) + A(2) - 1, A(1), HEX(0), true); line(A(0), A(1) + A(3) - 1, A(0) + A(2) - 1, A(1) + A(3) - 1, HEX(0), true);
                  line(A(0), A(1), A(0), A(1) + A(3) - 1, HEX(0), true); line(A(0) + A(2) - 1, A(1), A(0) + A(2) - 1, A(1) + A(3) - 1, HEX(0), true); break;
        case 'p': put(A(0), A(1), col); break;
        case 'O': case 'o':
            for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                if (!inCircle(x, y, A(0), A(1), A(2))) continue;
                bool edge = !inCircle(x - 1, y, A(0), A(1), A(2)) || !inCircle(x + 1, y, A(0), A(1), A(2)) || !inCircle(x, y - 1, A(0), A(1), A(2)) || !inCircle(x, y + 1, A(0), A(1), A(2));
                if (cmd == 'O' || edge) put(x, y, col);
            }
            break;
        case 'E': case 'e':
            for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                if (!inEllipse(x, y, A(0), A(1), A(2), A(3))) continue;
                bool edge = !inEllipse(x - 1, y, A(0), A(1), A(2), A(3)) || !inEllipse(x + 1, y, A(0), A(1), A(2), A(3)) || !inEllipse(x, y - 1, A(0), A(1), A(2), A(3)) || !inEllipse(x, y + 1, A(0), A(1), A(2), A(3));
                if (cmd == 'E' || edge) put(x, y, col);
            }
            break;
        case 'C': for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if (!inCircle(x, y, A(0), A(1), A(2))) put(x, y, 0); break;
        case 't': {
            float x0 = (float)A(0), y0 = (float)A(1), x1 = (float)A(2), y1 = (float)A(3), x2 = (float)A(4), y2 = (float)A(5);
            float ar = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0); if (ar == 0) break;
            for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                float w0 = ((x1 - x) * (y2 - y) - (y1 - y) * (x2 - x)) / ar, w1 = ((x2 - x) * (y0 - y) - (y2 - y) * (x0 - x)) / ar, w2 = 1 - w0 - w1;
                if (w0 >= -0.02f && w1 >= -0.02f && w2 >= -0.02f) put(x, y, col);
            }
            break;
        }
        case 'P': case 'Q': {
            int n = (int)a.size() / 2;
            for (int j = 1; j < n; j++) line(a[(j - 1) * 2], a[(j - 1) * 2 + 1], a[j * 2], a[j * 2 + 1], col, false);
            if (cmd == 'P' && n > 2) line(a[(n - 1) * 2], a[(n - 1) * 2 + 1], a[0], a[1], col, false);
            break;
        }
        case 'F': {
            int sx = A(0), sy = A(1); if (sx < 0 || sy < 0 || sx > 15 || sy > 15) break;
            u32 from = px[sy * 16 + sx]; if (from == col) break;
            std::vector<u32> keep(px, px + 256); std::vector<int> st = { sx, sy }; bool leak = false;
            while (!st.empty()) {
                int y = st.back(); st.pop_back(); int x = st.back(); st.pop_back();
                if (x < 0 || y < 0 || x > 15 || y > 15 || px[y * 16 + x] != from) continue;
                if (x == 0 || y == 0 || x == 15 || y == 15) leak = true;
                px[y * 16 + x] = col; st.insert(st.end(), { x + 1, y, x - 1, y, x, y + 1, x, y - 1 });
            }
            if (leak) memcpy(px, keep.data(), 256 * 4);
            break;
        }
        }
    }
}
static void drawKitIcon(int x, int y, int idx) {
    u32 px[256]; renderIcon(ICONS200[idx].cmds, px);
    for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) if (px[r * 16 + c]) pset(x + c, y + r, px[r * 16 + c]);
}
// plain grid of all 200 (20 x 10, in number order). cell = 16 px icon + pad, scaled; gridlines between cells when pad > 0.
// pad 0 and transparent bg gives a raw sprite atlas (icon n at x=(n-1)%20*16, y=(n-1)/20*16).
static void iconGrid(const std::string& path, int scale, int pad, u32 bg) {
    const int cols = 20, rows = 10, cell = 16 + pad * 2, W = (cols * cell + (pad ? 1 : 0)) * scale, H = (rows * cell + (pad ? 1 : 0)) * scale;
    std::vector<u32> img((size_t)W * H, bg);
    for (int i = 0; i < NICONS200; i++) {
        u32 px[256]; renderIcon(ICONS200[i].cmds, px);
        int ox = (i % cols) * cell + pad + (pad ? 1 : 0), oy = (i / cols) * cell + pad + (pad ? 1 : 0);
        for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) if (px[r * 16 + c])
            for (int sy = 0; sy < scale; sy++) for (int sx = 0; sx < scale; sx++) img[(size_t)((oy + r) * scale + sy) * W + (ox + c) * scale + sx] = withA(px[r * 16 + c], 255);
    }
    if (pad) for (int g = 0; g <= cols * cell; g += cell) for (int y = 0; y < H; y++) for (int s = 0; s < scale; s++) if (g * scale + s < W) img[(size_t)y * W + g * scale + s] = HEX(0x808080);
    if (pad) for (int g = 0; g <= rows * cell; g += cell) for (int x = 0; x < W; x++) for (int s = 0; s < scale; s++) if (g * scale + s < H) img[(size_t)(g * scale + s) * W + x] = HEX(0x808080);
    std::vector<u8> png; pngEncode(img.data(), W, H, png); writeFileSafe(path, png);
}
// a numbered sheet of all 200 in toolbox buttons, saved as a PNG (scale x pixel size)
static void iconSheet(const std::string& path, int scale) {
    const int cols = 20, rows = 10, cw = 34, ch = 42, W = cols * cw + 16, H = rows * ch + 34;
    uiResize(W, H); std::fill(g_ui.begin(), g_ui.end(), C_FACE);
    drawText(8, 10, "GQPaint icons 1-200 (src/iconkit.h)", C_TEXT);
    for (int i = 0; i < NICONS200; i++) {
        int x = 8 + (i % cols) * cw, y = 28 + (i / cols) * ch;
        bevelRaised(x + 4, y, 25, 25); drawKitIcon(x + 8, y + 4, i);
        std::string n = std::to_string(i + 1); drawText(x + 4 + (25 - textWidth(n)) / 2, y + 30, n, C_TEXT);
    }
    std::vector<u32> big((size_t)W * scale * H * scale);
    for (int y = 0; y < H * scale; y++) for (int x = 0; x < W * scale; x++) big[(size_t)y * W * scale + x] = withA(g_ui[(size_t)(y / scale) * W + x / scale], 255);
    std::vector<u8> png; pngEncode(big.data(), W * scale, H * scale, png); writeFileSafe(path, png);
    std::string list; for (int i = 0; i < NICONS200; i++) list += fmt("%d. %s\n", i + 1, ICONS200[i].name);
    std::vector<u8> txt(list.begin(), list.end()); writeFileSafe(path.substr(0, path.size() - 4) + ".txt", txt);
}
