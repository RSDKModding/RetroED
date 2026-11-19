#pragma once

#define OBJECT_COUNT_v5 (0x400)
// 0x800 scene objects, 0x40 reserved ones, and 0x100 spare slots for creation
#define RESERVE_ENTITY_COUNT_v5 (0x40)
#define TEMPENTITY_COUNT_v5     (0x100)
#define SCENEENTITY_COUNT_v5    (0x800)
#define ENTITY_COUNT_v5         (RESERVE_ENTITY_COUNT_v5 + SCENEENTITY_COUNT_v5 + TEMPENTITY_COUNT_v5)
#define TEMPENTITY_START_v5     (ENTITY_COUNT_v5 - TEMPENTITY_COUNT_v5)

#define TYPE_COUNT      (0x100)
#define TYPEGROUP_COUNT_v5 (0x104)

#define FOREACH_STACK_COUNT (0x400)

enum ActiveFlags {
    ACTIVE_NEVER,   // never update
    ACTIVE_ALWAYS,  // always update (even if paused/frozen)
    ACTIVE_NORMAL,  // always update (unless paused/frozen)
    ACTIVE_PAUSED,  // update if paused
    ACTIVE_BOUNDS,  // update if in x & y bounds
    ACTIVE_XBOUNDS, // update only if in x bounds (y bounds dont matter)
    ACTIVE_YBOUNDS, // update only if in y bounds (x bounds dont matter)
    ACTIVE_RBOUNDS, // update based on radius boundaries (updateRange.x = radius)
};

struct ForeachStackInfo {
    int id;
};

struct TypeGroupList {
    QList<ushort> entries;
};

struct StateHook {
    void (*state)();
    bool (*hook)(bool skippedState);
    bool priority;
};

struct ObjectHook {
    byte hash[0x10];
    GameObject **sVars;
};

namespace ModTable
{
    enum ModSuper {
        SUPER_UPDATE,
        SUPER_LATEUPDATE,
        SUPER_STATICUPDATE,
        SUPER_DRAW,
        SUPER_CREATE,
        SUPER_STAGELOAD,
        SUPER_EDITORLOAD,
        SUPER_EDITORDRAW,
        SUPER_SERIALIZE
    };

    void SuperInternal(GameObjectInfo *super, enum ModSuper callback, void *data);
    void ModRegisterGlobals();
    void ModRegisterObjectv5(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize, uint staticClassSize,
                             uint modClassSize, void (*update)(void), void (*lateUpdate)(void), void (*staticUpdate)(void),
                             void (*draw)(void), void (*create)(void *), void (*stageLoad)(void),
                             void (*editorLoad)(void), void (*editorDraw)(void), void (*serialize)(void), const char *inherited);
    void ModRegisterObjectv5U(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize, uint staticClassSize,
                             uint modClassSize, void (*update)(void), void (*lateUpdate)(void), void (*staticUpdate)(void),
                             void (*draw)(void), void (*create)(void *), void (*stageLoad)(void),
                             void (*editorLoad)(void), void (*editorDraw)(void), void (*serialize)(void), std::function<void(GameObject *)> staticLoad, const char *inherited);
    void ModRegisterObjectv5_STD(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize, uint staticClassSize,
                             uint modClassSize, std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                             std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                             std::function<void()> editorDraw, std::function<void()> serialize, const char *inherited);
    void ModRegisterObjectv5U_STD(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize, uint staticClassSize,
                              uint modClassSize, std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                              std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                              std::function<void()> editorDraw, std::function<void()> serialize, std::function<void(GameObject *)> staticLoad, const char *inherited);
    void ModRegisterObjectHook(GameObject **sVars, const char *name);
    void ModOverloadObject(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                         std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                         std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                         std::function<void()> editorDraw, std::function<void()> serialize, std::function<void(GameObject *)> staticLoad);

    void* ModGetGlobals(void);
    void ModSuper(int classID, enum ModSuper callback, void *data);

    void RegisterStaticVariablesGL(int gameLinkPos, GameObject **sVars, const char *name, uint classSize);

    GameObjectInfo *GetOverloadedObjectInfo(QString name);

}
namespace FunctionTable
{
void RegisterObjectv5(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                      void (*update)(void), void (*lateUpdate)(void), void (*staticUpdate)(void),
                      void (*draw)(void), void (*create)(void *), void (*stageLoad)(void),
                      void (*editorLoad)(void), void (*editorDraw)(void), void (*serialize)(void));
void RegisterObjectv5U(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                      void (*update)(void), void (*lateUpdate)(void), void (*staticUpdate)(void),
                      void (*draw)(void), void (*create)(void *), void (*stageLoad)(void),
                      void (*editorLoad)(void), void (*editorDraw)(void), void (*serialize)(void),
                      void (*staticLoad)(void *sVars));
void RegisterObjectv5_STD(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                      std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                      std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                      std::function<void()> editorDraw, std::function<void()> serialize);
void RegisterObjectv5U_STD(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                      std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                      std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                      std::function<void()> editorDraw, std::function<void()> serialize, void (*staticLoad)(GameObject *));

void RegisterStaticVariables(GameObject **sVars, const char *name, uint classSize);

void SetEditableVar(byte type, const char *name, byte obkect, int offset);

void SetActiveVariable(int objectID, const char *name);
void AddEnumVariable(const char *name);

ushort FindObject(const char *name);
void *GetEntity(ushort objectID);

int GetEntitySlot(void *entityPtr);

int GetEntityCount(ushort type, bool32 isActive);

bool32 GetActiveEntities(ushort group, void **entity);
bool32 GetAllEntities(ushort type, void **entity);

void BreakForeachLoop();

bool32 CheckOnScreen(void *entity, Vector2<int> *range);
bool32 CheckPosOnScreen(Vector2<int> *position, Vector2<int> *range);

void PrintLog(int mode, const char *message, ...);
} // namespace FunctionTable
