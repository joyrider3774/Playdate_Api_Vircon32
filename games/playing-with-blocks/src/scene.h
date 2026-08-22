/* *****************************************************************************
*  games/playing-with-blocks/src/scene.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scene.h. Upstream declares Scene as one            *
*  self-contained typedef'd anonymous struct with 3 inline function-pointer    *
*  fields (init/update/destroy), each taking a `struct Scene*` back-reference  *
*  to itself. Neither shape compiles as-is on this platform                    *
*  (VIRCON32_C_DIALECT.md): no typedef'd anonymous structs, and no inline      *
*  function-pointer struct fields at all - every function-pointer field must   *
*  be a separately-named typedef declared before the struct that uses it.     *
*  Standard fix for a self-referential struct that also needs named           *
*  function-pointer fields (see games/playing-with-blocks/README.md): forward *
*  -declare the bare tag first (`struct Scene;` - this alone makes the bare   *
*  name `Scene` usable as a type from this point on, per the "struct is a     *
*  definition-only keyword" rule - `struct Scene*` itself would NOT be a      *
*  legal use-site spelling), then declare the 3 function-pointer typedefs     *
*  referencing `Scene*`, then finally give the real body.                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SCENE_H
    #define SCENE_H

struct Scene;

typedef void(Scene*) SceneInitFunc;
typedef bool(Scene*) SceneUpdateFunc;
typedef void(Scene*) SceneDestroyFunc;

struct Scene
{
    int* name;

    SceneInitFunc* init;
    SceneUpdateFunc* update;
    SceneDestroyFunc* destroy;

    void* data;
};

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
