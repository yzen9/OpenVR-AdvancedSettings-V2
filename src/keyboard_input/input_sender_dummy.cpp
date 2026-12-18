#include "input_sender.h"

// Dummy backend for platforms without an input injection API (no X11, macOS).
// sendTokensAsInput() lives inline in input_sender.h and drives these hooks.
void initOsSystems()
{
    // dummy
}

void shutdownOsSystems()
{
    // dummy
}

void sendKeyPress( [[maybe_unused]] const Token token,
                   [[maybe_unused]] const KeyStatus status )
{
    // dummy
}
