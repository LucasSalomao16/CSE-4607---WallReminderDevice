#pragma once

// The panel font only has printable ASCII (32..126). Reminder text comes from
// the phone as UTF-8, and iPhones turn ' into ’ and " into “ ” on their own
// (Smart Punctuation). This converts UTF-8 to the closest ASCII the font has:
//   ’ ‘ → '    “ ” → "    – — → -    … → ...    é ã ç ñ → e a c n
// Anything else (emoji, other scripts) becomes '?'.
// out is always null-terminated. The ASCII text is never longer than the
// UTF-8 input, so out the same size as the input is always enough.
void toPanelAscii(const char* in, char* out, int outSize);
