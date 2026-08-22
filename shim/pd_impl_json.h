/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_json.h"                                *
*  --------------------------------------------------------------------------- *
*  Real implementation of playdate_json: a hand-written recursive-descent      *
*  JSON parser driving the decoder callback struct, plus a streaming          *
*  encoder. No Vircon32-specific asset pipeline needed - this is pure C       *
*  logic, unlike bitmaps/fonts/sound which need build-time asset baking.      *
*                                                                              *
*  Known, documented simplifications (not "bugs", explicit scope choices):    *
*   - No \uXXXX unicode escape decoding (only \n \t \r \" \\ \/) - an         *
*     unrecognized escape passes the following character through literally.  *
*   - decoder->returnString ("skip parsing, return subtree as raw text") is   *
*     not implemented - would need substring capture, which runs into        *
*     VIRCON32_C_DIALECT.md #17.1's "no pointer-minus-pointer arithmetic"     *
*     restriction the same way strchr-style code does.                       *
*   - decoder->path is never populated (optional per the real API).          *
*   - decodeError has no real line-number tracking (always reports line 0).  *
*   - The encoder's string writer does not escape control characters or      *
*     embedded quotes in output - fine for typical save-data (numbers,       *
*     simple identifiers/names), not for arbitrary user text.                *
*   - Every JSON string value (keys and values alike) is copied through a    *
*     fixed PD_JSON_MAX_STRING-word local buffer - a string longer than that  *
*     is silently truncated, not an error.                                   *
*                                                                              *
*  Real, deliberate fix over the literal real API: json_encoder gained a      *
*  `memberWrittenStack` field (pd_api_json.h) because the real API's own      *
*  startedTable/startedArray flags can't correctly track "does this nesting   *
*  level need a comma before its next member" once tables/arrays actually    *
*  nest - see that header's comment for why.                                 *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_JSON_H
    #define PD_IMPL_JSON_H

    #include "../include/pd_api.h"
    #include "string.h"
    #include "misc.h"
    #include "math.h"
// *****************************************************************************


#define PD_JSON_MAX_STRING 256

// literal tokens, as named globals (safer than passing bare string literals
// as call arguments - only confirmed to work as initializers, see this
// project's other shim files for the same caution)
int[5] g_json_lit_true  = "true";
int[6] g_json_lit_false = "false";
int[5] g_json_lit_null  = "null";

int[2] g_json_emit_comma  = ",";
int[2] g_json_emit_colon  = ":";
int[2] g_json_emit_space  = " ";
int[2] g_json_emit_quote  = "\"";
int[2] g_json_emit_brace_open  = "{";
int[2] g_json_emit_brace_close = "}";
int[2] g_json_emit_bracket_open  = "[";
int[2] g_json_emit_bracket_close = "]";
int[2] g_json_emit_newline = "\n";
int[3] g_json_emit_twospaces = "  ";
int[5] g_json_emit_null_text = "null";
int[6] g_json_emit_false_text = "false";
int[5] g_json_emit_true_text = "true";
int[64] g_json_err_unexpected = "unexpected character";


// =============================================================================
//   DECODER
// =============================================================================


// forward declarations - decode is a set of mutually recursive functions
void pd_json_parseValueAndCallback( int** pText, json_decoder* decoder, bool isTableContext, int* key, int index );
void* pd_json_parseObject( int** pText, json_decoder* decoder, int* name );
void* pd_json_parseArray( int** pText, json_decoder* decoder, int* name );
void pd_json_skipValue( int** pText );

bool pd_json_isDigit( int c )
{
    return (c >= '0' && c <= '9');
}

void pd_json_skipWhitespace( int** pText )
{
    int* t = *pText;
    while( *t == ' ' || *t == '\t' || *t == '\n' || *t == '\r' )
      t++;
    *pText = t;
}

// copies a quoted JSON string (with basic escape handling) starting AT the
// opening quote into buffer, leaves *pText just past the closing quote
void pd_json_parseString( int** pText, int* buffer, int maxLen )
{
    int* t = *pText;
    t++; // opening quote

    int i = 0;
    while( *t != '"' && *t != 0 && i < maxLen - 1 )
    {
        if( *t == '\\' )
        {
            t++;
            if( *t == 'n' )      buffer[i] = '\n';
            else if( *t == 't' ) buffer[i] = '\t';
            else if( *t == 'r' ) buffer[i] = '\r';
            else if( *t == '"' ) buffer[i] = '"';
            else if( *t == '\\' ) buffer[i] = '\\';
            else if( *t == '/' ) buffer[i] = '/';
            else buffer[i] = *t; // unrecognized escape: pass through literally
        }
        else
          buffer[i] = *t;

        i++;
        t++;
    }
    buffer[i] = 0;

    if( *t == '"' ) t++;
    *pText = t;
}

// no pointer-minus-pointer arithmetic on this platform (VIRCON32_C_DIALECT.md
// #17.1), so numbers are accumulated digit-by-digit instead of the usual
// "scan then atof() a substring" approach
void pd_json_parseNumber( int** pText, json_value* out )
{
    int* t = *pText;
    bool negative = false;
    bool isFloat = false;
    int intPart = 0;
    float floatValue = 0.0;
    float fractionScale = 0.1;

    if( *t == '-' ) { negative = true; t++; }

    while( pd_json_isDigit(*t) )
    {
        intPart = intPart * 10 + (*t - '0');
        t++;
    }
    floatValue = (float)intPart;

    if( *t == '.' )
    {
        isFloat = true;
        t++;
        while( pd_json_isDigit(*t) )
        {
            floatValue = floatValue + (*t - '0') * fractionScale;
            fractionScale = fractionScale / 10.0;
            t++;
        }
    }

    if( *t == 'e' || *t == 'E' )
    {
        isFloat = true;
        t++;
        bool expNegative = false;
        if( *t == '+' ) t++;
        else if( *t == '-' ) { expNegative = true; t++; }

        int exponent = 0;
        while( pd_json_isDigit(*t) )
        {
            exponent = exponent * 10 + (*t - '0');
            t++;
        }

        float multiplier = pow( 10.0, (float)exponent );
        if( expNegative ) floatValue = floatValue / multiplier;
        else               floatValue = floatValue * multiplier;
    }

    if( negative )
    {
        intPart = -intPart;
        floatValue = -floatValue;
    }

    if( isFloat )
    {
        out->type = kJSONFloat;
        out->data.floatval = floatValue;
    }
    else
    {
        out->type = kJSONInteger;
        out->data.intval = intPart;
    }

    *pText = t;
}

bool pd_json_matchLiteral( int** pText, int* literal )
{
    int* t = *pText;
    int* l = literal;

    while( *l != 0 )
    {
        if( *t != *l ) return false;
        t++;
        l++;
    }

    *pText = t;
    return true;
}

// parses exactly one JSON value at the current position and invokes the
// matching decoder callback (didDecodeTableValue/didDecodeArrayValue) -
// centralizing "parse + callback" here (rather than returning a value up to
// the caller) sidesteps a real lifetime problem: string values live in a
// LOCAL buffer that must stay valid only until the callback fires, which
// this function's own scope guarantees but returning it further up would not.
void pd_json_parseValueAndCallback( int** pText, json_decoder* decoder, bool isTableContext, int* key, int index )
{
    pd_json_skipWhitespace( pText );
    int c = **pText;

    json_value value;

    if( c == '{' )
    {
        void* result = pd_json_parseObject( pText, decoder, key );
        value.type = kJSONTable;
        value.data.tableval = result;
    }
    else if( c == '[' )
    {
        void* result = pd_json_parseArray( pText, decoder, key );
        value.type = kJSONArray;
        value.data.arrayval = result;
    }
    else if( c == '"' )
    {
        int[PD_JSON_MAX_STRING] buffer;
        pd_json_parseString( pText, buffer, PD_JSON_MAX_STRING );

        value.type = kJSONString;
        value.data.stringval = buffer;

        if( isTableContext )
        {
            if( decoder->didDecodeTableValue != NULL )
              decoder->didDecodeTableValue( decoder, key, &value );
        }
        else
        {
            if( decoder->didDecodeArrayValue != NULL )
              decoder->didDecodeArrayValue( decoder, index, &value );
        }
        return; // buffer must not be used past this point - see function comment
    }
    else if( c == 't' )
    {
        pd_json_matchLiteral( pText, g_json_lit_true );
        value.type = kJSONTrue;
    }
    else if( c == 'f' )
    {
        pd_json_matchLiteral( pText, g_json_lit_false );
        value.type = kJSONFalse;
    }
    else if( c == 'n' )
    {
        pd_json_matchLiteral( pText, g_json_lit_null );
        value.type = kJSONNull;
    }
    else if( c == '-' || pd_json_isDigit(c) )
    {
        pd_json_parseNumber( pText, &value );
    }
    else
    {
        if( decoder->decodeError != NULL )
          decoder->decodeError( decoder, g_json_err_unexpected, 0 );
        value.type = kJSONNull;
    }

    if( isTableContext )
    {
        if( decoder->didDecodeTableValue != NULL )
          decoder->didDecodeTableValue( decoder, key, &value );
    }
    else
    {
        if( decoder->didDecodeArrayValue != NULL )
          decoder->didDecodeArrayValue( decoder, index, &value );
    }
}

void* pd_json_parseObject( int** pText, json_decoder* decoder, int* name )
{
    if( decoder->willDecodeSublist != NULL )
      decoder->willDecodeSublist( decoder, name, kJSONTable );

    (*pText)++; // skip '{'
    pd_json_skipWhitespace( pText );

    if( **pText == '}' )
    {
        (*pText)++;
    }
    else
    {
        bool more = true;
        while( more )
        {
            pd_json_skipWhitespace( pText );

            int[PD_JSON_MAX_STRING] keyBuffer;
            if( **pText == '"' )
              pd_json_parseString( pText, keyBuffer, PD_JSON_MAX_STRING );
            else
              keyBuffer[0] = 0; // malformed input: proceed with an empty key rather than crash

            pd_json_skipWhitespace( pText );
            if( **pText == ':' ) (*pText)++;
            pd_json_skipWhitespace( pText );

            bool shouldDecode = true;
            if( decoder->shouldDecodeTableValueForKey != NULL )
              shouldDecode = decoder->shouldDecodeTableValueForKey( decoder, keyBuffer );

            if( shouldDecode )
              pd_json_parseValueAndCallback( pText, decoder, true, keyBuffer, 0 );
            else
              pd_json_skipValue( pText );

            pd_json_skipWhitespace( pText );

            if( **pText == ',' ) (*pText)++;
            else more = false;
        }

        pd_json_skipWhitespace( pText );
        if( **pText == '}' ) (*pText)++;
    }

    void* result = NULL;
    if( decoder->didDecodeSublist != NULL )
      result = decoder->didDecodeSublist( decoder, name, kJSONTable );

    return result;
}

void* pd_json_parseArray( int** pText, json_decoder* decoder, int* name )
{
    if( decoder->willDecodeSublist != NULL )
      decoder->willDecodeSublist( decoder, name, kJSONArray );

    (*pText)++; // skip '['
    pd_json_skipWhitespace( pText );

    if( **pText == ']' )
    {
        (*pText)++;
    }
    else
    {
        int index = 0;
        bool more = true;

        while( more )
        {
            pd_json_skipWhitespace( pText );

            bool shouldDecode = true;
            if( decoder->shouldDecodeArrayValueAtIndex != NULL )
              shouldDecode = decoder->shouldDecodeArrayValueAtIndex( decoder, index );

            if( shouldDecode )
              pd_json_parseValueAndCallback( pText, decoder, false, NULL, index );
            else
              pd_json_skipValue( pText );

            index++;
            pd_json_skipWhitespace( pText );

            if( **pText == ',' ) (*pText)++;
            else more = false;
        }

        pd_json_skipWhitespace( pText );
        if( **pText == ']' ) (*pText)++;
    }

    void* result = NULL;
    if( decoder->didDecodeSublist != NULL )
      result = decoder->didDecodeSublist( decoder, name, kJSONArray );

    return result;
}

// syntactically consumes one value without firing any callbacks (used when
// shouldDecodeTableValueForKey/shouldDecodeArrayValueAtIndex says "skip") -
// reuses the real parse machinery against an all-NULL decoder rather than a
// separate hand-rolled brace-matching skip routine, so it can never drift
// out of sync with what the real parser actually accepts as a value.
void pd_json_skipValue( int** pText )
{
    json_decoder nullDecoder;
    nullDecoder.decodeError = NULL;
    nullDecoder.willDecodeSublist = NULL;
    nullDecoder.shouldDecodeTableValueForKey = NULL;
    nullDecoder.didDecodeTableValue = NULL;
    nullDecoder.shouldDecodeArrayValueAtIndex = NULL;
    nullDecoder.didDecodeArrayValue = NULL;
    nullDecoder.didDecodeSublist = NULL;
    nullDecoder.userdata = NULL;
    nullDecoder.returnString = 0;
    nullDecoder.path = NULL;

    pd_json_parseValueAndCallback( pText, &nullDecoder, false, NULL, 0 );
}

// -----------------------------------------------------------------------------

int pd_impl_json_decodeString( json_decoder* decoder, int* jsonString, json_value* outval )
{
    int* text = jsonString;
    pd_json_skipWhitespace( &text );

    // FIX (found via probes/p7_json: didDecodeArrayValue fired 4 times for a
    // 3-element array): an object/array root must NOT also flow through
    // parseValueAndCallback's normal dispatch, because its tail unconditionally
    // fires didDecodeArrayValue(decoder, 0, value) wrapping the ENTIRE parsed
    // object/array as a spurious extra "item" on top of the real per-child
    // callbacks parseObject/parseArray already fired while building it. Only
    // an actually-bare SCALAR root (a lone number/string/bool/null with no
    // enclosing {}/[]) should get that synthetic pos=0 callback - that's the
    // real API's documented case ("if pos==0, this was a bare value at the
    // root of the file"), not "any root value, objects and arrays included".
    if( *text == '{' )
      pd_json_parseObject( &text, decoder, NULL );
    else if( *text == '[' )
      pd_json_parseArray( &text, decoder, NULL );
    else
      pd_json_parseValueAndCallback( &text, decoder, false, NULL, 0 );

    if( outval != NULL )
      outval->type = kJSONNull; // root value isn't captured into outval in this pass

    return 1;
}

int pd_impl_json_decode( json_decoder* decoder, json_reader* reader, json_value* outval )
{
    int capacity = 4096;
    int* buffer = (int*)malloc( capacity );
    int total = 0;

    while( true )
    {
        if( total + 256 >= capacity )
        {
            int newCapacity = capacity * 2;
            int* newBuffer = (int*)malloc( newCapacity );
            memcpy( newBuffer, buffer, total );
            free( buffer );
            buffer = newBuffer;
            capacity = newCapacity;
        }

        int n = reader->read( reader->userdata, buffer + total, 256 );
        if( n <= 0 ) break;
        total += n;
    }

    buffer[total] = 0;

    int result = pd_impl_json_decodeString( decoder, buffer, outval );
    free( buffer );
    return result;
}


// =============================================================================
//   ENCODER
// =============================================================================


void pd_json_emit( json_encoder* encoder, int* str )
{
    int len = strlen( str );
    encoder->writeStringFunc( encoder->userdata, str, len );
}

void pd_impl_json_writeIndent( json_encoder* encoder )
{
    if( !encoder->pretty ) return;

    pd_json_emit( encoder, g_json_emit_newline );
    for( int i = 0; i < encoder->depth; i++ )
      pd_json_emit( encoder, g_json_emit_twospaces );
}

// called before writing ANY member (a table key, an array element, or a
// nested table/array's own opening brace/bracket) - handles the comma and
// indentation for "another item at the current level", using
// memberWrittenStack[depth-1] (the CURRENT active level at time of call,
// since depth hasn't been pushed for a not-yet-opened nested structure) -
// see pd_api_json.h's comment on memberWrittenStack for why this exists.
void pd_impl_json_beforeMember( json_encoder* encoder )
{
    int idx = encoder->depth - 1;

    if( idx >= 0 && encoder->memberWrittenStack[idx] )
      pd_json_emit( encoder, g_json_emit_comma );

    pd_impl_json_writeIndent( encoder );

    if( idx >= 0 )
      encoder->memberWrittenStack[idx] = 1;
}

void pd_impl_json_pushLevel( json_encoder* encoder )
{
    if( encoder->depth < PD_JSON_MAX_DEPTH )
      encoder->memberWrittenStack[encoder->depth] = 0;
    encoder->depth++;
}

bool pd_impl_json_popLevel( json_encoder* encoder )
{
    encoder->depth--;
    int idx = encoder->depth;
    return (idx >= 0 && idx < PD_JSON_MAX_DEPTH && encoder->memberWrittenStack[idx] != 0);
}

// FIX (found via probes/p7_json, a red-screen debug printout showing
// `"arr":,[1,2]` - an extra comma right after the key): startTable/startArray
// must NOT call beforeMember() themselves. The comma+indent for "this is a
// new item at the current level" was already fully handled by whichever
// caller announced this value's SLOT - addTableMember (which emitted the
// "key": part) or addArrayMember (which emitted the element's own
// comma+indent) - the real API's calling convention always has one of those
// immediately precede a nested startTable/startArray used as a value. Only
// the true document root skips both (depth is 0, nothing to separate from),
// where beforeMember would have been a no-op anyway - so dropping it here
// loses nothing and fixes the double-comma.
void pd_impl_json_startTable( json_encoder* encoder )
{
    pd_json_emit( encoder, g_json_emit_brace_open );
    pd_impl_json_pushLevel( encoder );
    encoder->startedTable = 1;
}

void pd_impl_json_addTableMember( json_encoder* encoder, int* name, int len )
{
    pd_impl_json_beforeMember( encoder );
    pd_json_emit( encoder, g_json_emit_quote );
    encoder->writeStringFunc( encoder->userdata, name, len );
    pd_json_emit( encoder, g_json_emit_quote );
    pd_json_emit( encoder, g_json_emit_colon );
    if( encoder->pretty )
      pd_json_emit( encoder, g_json_emit_space );
}

void pd_impl_json_endTable( json_encoder* encoder )
{
    bool hadMembers = pd_impl_json_popLevel( encoder );
    if( hadMembers )
      pd_impl_json_writeIndent( encoder );
    pd_json_emit( encoder, g_json_emit_brace_close );
}

// see pd_impl_json_startTable's comment - same fix, same reasoning
void pd_impl_json_startArray( json_encoder* encoder )
{
    pd_json_emit( encoder, g_json_emit_bracket_open );
    pd_impl_json_pushLevel( encoder );
    encoder->startedArray = 1;
}

void pd_impl_json_addArrayMember( json_encoder* encoder )
{
    pd_impl_json_beforeMember( encoder );
}

void pd_impl_json_endArray( json_encoder* encoder )
{
    bool hadMembers = pd_impl_json_popLevel( encoder );
    if( hadMembers )
      pd_impl_json_writeIndent( encoder );
    pd_json_emit( encoder, g_json_emit_bracket_close );
}

void pd_impl_json_writeNull( json_encoder* encoder )  { pd_json_emit( encoder, g_json_emit_null_text ); }
void pd_impl_json_writeFalse( json_encoder* encoder ) { pd_json_emit( encoder, g_json_emit_false_text ); }
void pd_impl_json_writeTrue( json_encoder* encoder )  { pd_json_emit( encoder, g_json_emit_true_text ); }

void pd_impl_json_writeInt( json_encoder* encoder, int num )
{
    int[16] buf;
    itoa( num, buf, 10 );
    pd_json_emit( encoder, buf );
}

void pd_impl_json_writeFloat( json_encoder* encoder, float num )
{
    int[32] buf;
    ftoa( num, buf );
    pd_json_emit( encoder, buf );
}

// NOTE: does not escape " \ or control characters in str - fine for simple
// identifiers/names, not safe for arbitrary user text (see file header)
void pd_impl_json_writeString( json_encoder* encoder, int* str, int len )
{
    pd_json_emit( encoder, g_json_emit_quote );
    encoder->writeStringFunc( encoder->userdata, str, len );
    pd_json_emit( encoder, g_json_emit_quote );
}

void pd_impl_json_initEncoder( json_encoder* encoder, json_writeFunc* write, void* userdata, int pretty )
{
    encoder->writeStringFunc = write;
    encoder->userdata = userdata;
    encoder->pretty = pretty;
    encoder->startedTable = 0;
    encoder->startedArray = 0;
    encoder->depth = 0;

    for( int i = 0; i < PD_JSON_MAX_DEPTH; i++ )
      encoder->memberWrittenStack[i] = 0;

    encoder->startArray = &pd_impl_json_startArray;
    encoder->addArrayMember = &pd_impl_json_addArrayMember;
    encoder->endArray = &pd_impl_json_endArray;
    encoder->startTable = &pd_impl_json_startTable;
    encoder->addTableMember = &pd_impl_json_addTableMember;
    encoder->endTable = &pd_impl_json_endTable;
    encoder->writeNull = &pd_impl_json_writeNull;
    encoder->writeFalse = &pd_impl_json_writeFalse;
    encoder->writeTrue = &pd_impl_json_writeTrue;
    encoder->writeInt = &pd_impl_json_writeInt;
    encoder->writeDouble = &pd_impl_json_writeFloat;
    encoder->writeString = &pd_impl_json_writeString;
}


// -----------------------------------------------------------------------------
//   wiring
// -----------------------------------------------------------------------------

void pd_impl_json_init( PlaydateAPI* api )
{
    api->json->initEncoder = &pd_impl_json_initEncoder;
    api->json->decode = &pd_impl_json_decode;
    api->json->decodeString = &pd_impl_json_decodeString;
}


// *****************************************************************************
    #endif
// *****************************************************************************
