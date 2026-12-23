#pragma once

// A Windows virtual key and the modifiers that produce a character.
struct KeyStroke
{
    int key = 0;
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
};

// Reads the result of VkKeyScanW for an ASCII character. The key is 0 when the
// keyboard layout has no way to type it.
[[nodiscard]] inline KeyStroke decodeKeyScan( const short scan,
                                              const char character ) noexcept
{
    KeyStroke stroke;
    if ( scan == -1 )
    {
        // Letters and digits have the same key code in every layout, even in
        // those that type another alphabet.
        if ( character >= 'a' && character <= 'z' )
        {
            stroke.key = character - 'a' + 'A';
        }
        else if ( ( character >= 'A' && character <= 'Z' )
                  || ( character >= '0' && character <= '9' ) )
        {
            stroke.key = character;
        }
        return stroke;
    }
    stroke.key = scan & 0xFF;
    stroke.shift = scan & 0x100;
    stroke.ctrl = scan & 0x200;
    stroke.alt = scan & 0x400;
    return stroke;
}
