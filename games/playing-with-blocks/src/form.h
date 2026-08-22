/* *****************************************************************************
*  games/playing-with-blocks/src/form.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/form.h. Dialect changes from upstream:            *
*   - `typedef enum FormFieldType {...} FormFieldType;` (a real, tagged C     *
*     enum) is rejected by this compiler - see src/game.c's header comment.   *
*     Replaced with plain #define int constants.                              *
*   - `Dimensions` (4 ints = 4 words) is fine to keep AS A STRUCT MEMBER by   *
*     value (FormField.dimensions) - only a function parameter/return        *
*     crossing a call boundary is capped at 1 word on this platform           *
*     (VIRCON32_C_DIALECT.md SS15.1). Every function that took `Dimensions    *
*     dimensions` by value upstream now takes `Dimensions* dimensions`        *
*     instead - confirmed necessary (not just the "struct is a               *
*     definition-only keyword" quirk) against a standalone probe before      *
*     writing this file: a bare 4-word by-value struct parameter fails to    *
*     compile ("functions cannot pass arguments of size > 1"), while a       *
*     whole-struct assignment that never crosses a function boundary         *
*     (`field->dimensions = *dimensions;` in form.c) compiles and works      *
*     fine.                                                                   *
*   - `struct FormFieldListItem* next;` (self-referential) drops the         *
*     `struct` keyword at its own use site - the bare tag                    *
*     `FormFieldListItem* next;` inside the struct's own body is the only    *
*     legal spelling.                                                        *
*   - `const char*` -> `int*` throughout. `char* value` (FormSeedField's     *
*     mutable per-character buffer) -> `int* value` for the same reason -    *
*     strings are plain int-arrays on this platform, no separate `char`      *
*     type is used project-wide.                                             *
*   - `typedef void (*FormButtonFieldHandler)(void* data);` (old-style       *
*     function-pointer typedef syntax) -> `typedef void(void*)               *
*     FormButtonFieldHandler;`, this dialect's own typedef'd-function-       *
*     pointer spelling (VIRCON32_C_DIALECT.md's central ABI idiom, used      *
*     throughout every pd_api/*.h header in this project).                   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef FORM_H
    #define FORM_H

    // Length of characters of a Seed field (WITHOUT NULL)
    #define FORM_SEED_FIELD_LENGTH 8

    #define kSeed 0
    #define kNumerical 1
    #define kBoolean 2
    #define kButton 3

struct Dimensions
{
    int x;
    int y;
    int width;
    int height;
};

struct FormField
{
    int type;
    Dimensions dimensions;

    int* label;

    int labelFontSize;
    int valueFontSize;

    // Holds data specific to the field type
    void* details;
};

struct FormFieldListItem
{
    FormField* field;
    FormFieldListItem* next;
};

// Houses the state of buttons held for button repeats
struct ButtonRepeatState
{
    // Current buttons being held (only holds diretction buttons)
    PDButtons buttons;

    // Whether the button has been pressed long enough to start repeating
    bool isCharged;

    // Current frame count
    int frames;
};

struct Form
{
    FormFieldListItem* fieldListHead;
    FormFieldListItem* fieldListTail;
    FormFieldListItem* focusedFieldItem;

    ButtonRepeatState btnRepeat;

    int focusFrameCount;
    bool focusFlipFlop;
};

// Create a new form
Form* formCreate( void );

// Create a Seed field, used to set a hexadecimal-based seed for the RNG
FormField* formCreateSeedField( Dimensions* dimensions, int* label, int* value, int labelFontSize, int valueFontSize );

// Create a Numerical field, used to increment/decrement a number
FormField* formCreateNumericalField( Dimensions* dimensions, int* label, int* value, int minValue, int maxValue, int labelFontSize, int valueFontSize );

// Create a Boolean field, used as a Yes/No field
FormField* formCreateBooleanField( Dimensions* dimensions, int* label, bool* value, int labelFontSize, int valueFontSize );

typedef void(void*) FormButtonFieldHandler;

// Create a Button field, which will call the handler function when pressed
FormField* formCreateButtonField( Dimensions* dimensions, int* value, int labelFontSize, int valueFontSize, void* data, FormButtonFieldHandler* handler );

// Add a field to a form
void formAddField( Form* form, FormField* field );

// Change focus to a given field
void formFocus( Form* form, FormField* field );

// Update/draw form. Should be called every frame
void formUpdate( Form* form );

// Destroy and deallocate a form
void formDestroy( Form* form );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
