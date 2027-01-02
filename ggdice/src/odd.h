// odd.h - written by the self test "tune": the feet of the odd dice, one letter for each
#pragma once
struct OddFeet { int n; const char* p; int layout; };
static const OddFeet ODD_FEET[] = {
    { 9, "JFDGJJIDF", 0 },
    { 11, "F9ZLH>;MEDV", 0 },
    { 13, "DBK:S7LUNM7JM", 5 },
};
