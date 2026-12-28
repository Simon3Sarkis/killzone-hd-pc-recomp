#pragma once
// in namespace tmx::rt, after input.h; also for launcher/tests. The same as the table in launcher/src/options.cpp
// The keys, by the names of the game's own page of controls, in the order select, l3, r3, start, up, right, down, left, l2, r2, l1, r1, triangle, circle, cross, square, left stick, right stick
static const input::OwnKey kKeys[input::INPUTS] = {
    { "Objectives", { VK_TAB } }, { "Sprint", { VK_LSHIFT } }, { "Zoom", { VK_RBUTTON } }, { "Pause", { VK_ESCAPE } }, { "Next weapon", { input::WHEEL_UP } }, { "D-pad right", {} }, { "Previous weapon", { input::WHEEL_DOWN } }, { "D-pad left", {} },
    { "Crouch", { VK_LCONTROL, 'C' } }, { "Throw a grenade", { 'G' } }, { "Secondary fire", { VK_MBUTTON, 'F' } }, { "Primary fire", { VK_LBUTTON } }, { "Select weapon", { 'Q' } }, { "Heat vision", { 'V' } }, { "Action", { 'E', VK_SPACE } }, { "Reload", { 'R' } },
    { "Left", { 'A' } }, { "Right", { 'D' } }, { "Forward", { 'W' } }, { "Back", { 'S' } }, { "Look left", { VK_LEFT } }, { "Look right", { VK_RIGHT } }, { "Look up", { VK_UP } }, { "Look down", { VK_DOWN } } };
