#include "includes.hpp"
#include "tools/sceneeditorv5.hpp"

#include <RSDKv5/scenev5.hpp>

QMap<uint, uint> superLevels;
int inheritLevel = 0;
std::vector<GameObjectInfo *> allocatedInherits;

//std::vector<StateHook> stateHookList;
std::vector<ObjectHook> objectHookList;

void ModTable::ModRegisterObjectv5(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize,
        uint staticClassSize, uint modClassSize, void (*update)(void),
        void (*lateUpdate)(void), void (*staticUpdate)(void),
        void (*draw)(void), void (*create)(void *),
        void (*stageLoad)(void), void (*editorLoad)(void),
        void (*editorDraw)(void), void (*serialize)(void), const char *inherited){
    return ModRegisterObjectv5_STD(sVars, modSVars, name, entityClassSize, staticClassSize, modClassSize, update, lateUpdate, staticUpdate,
                        draw, create, stageLoad, editorLoad, editorDraw, serialize, inherited);

}
void ModTable::ModRegisterObjectv5U(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize,
        uint staticClassSize, uint modClassSize, void (*update)(void),
        void (*lateUpdate)(void), void (*staticUpdate)(void),
        void (*draw)(void), void (*create)(void *),
        void (*stageLoad)(void), void (*editorLoad)(void),
        void (*editorDraw)(void), void (*serialize)(void), std::function<void(GameObject *)> staticLoad, const char *inherited)
{
    return ModRegisterObjectv5U_STD(sVars, modSVars, name, entityClassSize, staticClassSize, modClassSize, update, lateUpdate, staticUpdate,
                             draw, create, stageLoad, editorLoad, editorDraw, serialize, staticLoad, inherited);
}

void ModTable::ModRegisterObjectv5_STD(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize,
                                   uint staticClassSize, uint modClassSize, std::function<void()> update, std::function<void()> lateUpdate,
                                       std::function<void()> staticUpdate, std::function<void()> draw, std::function<void(void *)> create,
                                       std::function<void()> stageLoad, std::function<void()> editorLoad, std::function<void()> editorDraw,
                                       std::function<void()> serialize, const char *inherited){
    return ModRegisterObjectv5U_STD(sVars, modSVars, name, entityClassSize, staticClassSize, modClassSize, update, lateUpdate, staticUpdate,
                         draw, create, stageLoad, editorLoad, editorDraw, serialize, NULL, inherited);

}
void ModTable::ModRegisterObjectv5U_STD(GameObject **sVars, GameObject **modSVars, const char *name, uint entityClassSize,
                                    uint staticClassSize, uint modClassSize, std::function<void()> update, std::function<void()> lateUpdate,
                                    std::function<void()> staticUpdate, std::function<void()> draw, std::function<void(void *)> create,
                                    std::function<void()> stageLoad, std::function<void()> editorLoad, std::function<void()> editorDraw,
                                    std::function<void()> serialize, std::function<void(GameObject *)> staticLoad, const char *inherited)
{
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];

    GameObjectInfo *inherit = NULL;
    QList<GameObjectInfo> *gameObjList = &v5Editor->gameLinks.first().gameObjectList;
    int preCount  = gameObjList->count();
    for (int i = 0; i < gameObjList->count(); ++i) {
        if ((memcmp(gameObjList->at(i).hash, data, (0x10 * sizeof(byte))) == 0)) {
            inherit          = new GameObjectInfo(gameObjList->at(i));
            allocatedInherits.push_back(inherit);
            --preCount;
            if (!inherited)
                inherited = name;
            break;
        }
    }

    if (inherited) {
        byte data[0x10];
        hashData = Utils::getMd5HashByteArray(QString(inherited));
        for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];
        if (!inherit) {
            for (int i = 0; i < preCount; ++i) {
                if ((memcmp(gameObjList->at(i).hash, data, (0x10 * sizeof(byte))) == 0)) {
                    inherit = new GameObjectInfo(gameObjList->at(i));
                    allocatedInherits.push_back(inherit);
                    break;
                }
            }
        }

        if (!inherit)
            inherited = NULL;
    }

    if (inherited) {
        if (inherit->entityClassSize > entityClassSize)
            entityClassSize = inherit->entityClassSize;
    }

    if (inherit){
        ModTable::ModOverloadObject(sVars, name, entityClassSize, staticClassSize,
            nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    } else{
        FunctionTable::RegisterObjectv5U(sVars, name, entityClassSize, staticClassSize, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                    nullptr, nullptr);
    }
    GameObjectInfo *info = v5Editor->GetObjectInfo(name);
    if (update)       info->update       = update;
    if (lateUpdate)   info->lateUpdate   = lateUpdate;
    if (staticUpdate) info->staticUpdate = staticUpdate;
    if (draw)         info->draw         = draw;
    if (create)       info->create       = create;
    if (stageLoad)    info->stageLoad    = stageLoad;
    if (staticLoad && v5Editor->viewer->engineRevision == 3)
        info->staticLoad   = staticLoad;
    if (editorLoad)   info->editorLoad   = editorLoad;
    if (editorDraw)   info->editorDraw   = editorDraw;
    if (serialize)    info->serialize    = serialize;
    if (inherited) {
        info->inherited = inherit;

        if ((memcmp(info->hash, inherit->hash, (0x10 * sizeof(byte))) == 0)) {
            // we override an obj and lets set staticVars
            info->sVars           = inherit->sVars;
            info->staticClassSize = inherit->staticClassSize;
            if (sVars) {
                // give them a hook
                ModRegisterObjectHook(sVars, name);
            }

            if (modSVars && modClassSize) {
                QByteArray objName = QString(v5Editor->gameLinks.last().dllName + "_" + name).toUtf8();
                v5Editor->gameLinks.last().sVars[info->hash] = { objName, modSVars, modClassSize };
            }
        }

        if (!update)       info->update       = [info]() { SuperInternal(info, SUPER_UPDATE, NULL); };
        if (!lateUpdate)   info->lateUpdate   = [info]() { SuperInternal(info, SUPER_LATEUPDATE, NULL); };
        if (!staticUpdate) info->staticUpdate = [info]() { SuperInternal(info, SUPER_STATICUPDATE, NULL); };
        if (!draw)         info->draw         = [info]() { SuperInternal(info, SUPER_DRAW, NULL); };
        if (!create)       info->create       = [info](void* data) { SuperInternal(info, SUPER_CREATE, data); };
        if (!stageLoad)    info->stageLoad    = [info]() { SuperInternal(info, SUPER_STAGELOAD, NULL); };
        // Don't inherit staticLoad, that should be per-struct
        //if (v5Editor->viewer->engineRevision == 3 && staticLoad)
        //  if (!staticLoad)   info->staticLoad = info->inherited->staticLoad;
        if (!editorLoad)   info->editorLoad   = [info]() { SuperInternal(info, SUPER_EDITORLOAD, NULL); };
        if (!editorDraw)   info->editorDraw   = [info]() { SuperInternal(info, SUPER_EDITORDRAW, NULL); };
        if (!serialize)    info->serialize    = [info]() { SuperInternal(info, SUPER_SERIALIZE, NULL); };
    }
}

void ModTable::ModRegisterGlobals(){
    PrintLog(QString("Globals Registered"));
}
void ModTable::ModRegisterObjectHook(GameObject **sVars, const char *name){
    if (!sVars || !name)
        return;
    ObjectHook hook;
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    for (int i = 0; i < 0x10; ++i)
        hook.hash[i] = hashData[i];

    hook.sVars = sVars;

    objectHookList.push_back(hook);
}

void* ModTable::ModGetGlobals(){
    return v5Editor->gameLinks.last().globalVariablesPtr;
}
void ModTable::SuperInternal(GameObjectInfo *super, enum ModSuper callback, void *data)
{

    bool32 override = false;
    if (!super->inherited)
        return; // Mod.Super on an object that's literally an original object why did you do this
    ++superLevels[inheritLevel];
    if ((memcmp(super->hash, super->inherited->hash, (0x10 * sizeof(byte))) == 0)) {
        // entity override
        override = true;
        for (uint i = 0; i < superLevels[inheritLevel]; i++) {
            if (!super->inherited)
                break; // *do not* cap superLevel because if we do we'll break things even more than what we had to do to get here
            super = super->inherited;
        }
    }
    else {
        // basic entity inherit
        inheritLevel++;
        super = super->inherited;
    }

    switch (callback) {
        case SUPER_UPDATE:
            if (super->update)
                super->update();
            break;

        case SUPER_LATEUPDATE:
            if (super->lateUpdate)
                super->lateUpdate();
            break;

        case SUPER_STATICUPDATE:
            if (super->staticUpdate)
                super->staticUpdate();
            break;

        case SUPER_DRAW:
            if (super->draw)
                super->draw();
            break;

        case SUPER_CREATE:
            if (super->create)
                super->create(data);
            break;

        case SUPER_STAGELOAD:
            if (super->stageLoad)
                super->stageLoad();
            break;

        case SUPER_EDITORLOAD:
            if (super->editorLoad)
                super->editorLoad();
            break;

        case SUPER_EDITORDRAW:
            if (super->editorDraw)
                super->editorDraw();
            break;

        case SUPER_SERIALIZE:
            if (super->serialize)
                super->serialize();
            break;
    }

    if (!override)
        inheritLevel--;
    superLevels[inheritLevel]--;
}

void ModTable::ModSuper(int classID, enum ModSuper callback, void *data){
    return SuperInternal(v5Editor->GetObjectInfo(v5Editor->viewer->objects[classID].name), callback, data);
}

void ModTable::ModOverloadObject(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
                                         std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                                         std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                                         std::function<void()> editorDraw, std::function<void()> serialize, std::function<void(GameObject *)> staticLoad)
{
    GameObjectInfo *info = v5Editor->GetObjectInfo(name);
    if (entityClassSize > sizeof(GameEntityBasev1))
        PrintLog("Class exceeds max entity memory: " + QString(name));
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];

    memcpy(info->hash, data, 0x10 * sizeof(byte));
    info->sVars           = sVars;
    info->entityClassSize = entityClassSize;
    info->staticClassSize = staticClassSize;
    info->update          = update;
    info->lateUpdate      = lateUpdate;
    info->staticUpdate    = staticUpdate;
    info->draw            = draw;
    info->create          = create;
    info->stageLoad       = stageLoad;
    info->editorLoad      = editorLoad;
    info->editorDraw      = editorDraw;
    info->serialize       = serialize;
    info->staticLoad      = staticLoad;
    info->name            = name;
}
void ModTable::RegisterStaticVariablesGL(int pos, GameObject **sVars, const char *name, uint classSize)
{
    if (!v5Editor)
        return;
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];
    uint hash[4];
    memcpy(hash, data, 0x10 * sizeof(byte));

    allocateStorage(v5Editor->dataStorage, classSize, (void **)sVars, DATASET_STG, true);

    GameObjectInfo info{};
    memcpy(info.hash, data, 0x10 * sizeof(byte));
    info.sVars           = sVars;
    info.entityClassSize = 0;
    info.staticClassSize = classSize;
    info.update          = NULL;
    info.lateUpdate      = NULL;
    info.staticUpdate    = NULL;
    info.draw            = NULL;
    info.create          = NULL;
    info.stageLoad       = NULL;
    info.editorLoad      = NULL;
    info.editorDraw      = NULL;
    info.serialize       = NULL;
    info.staticLoad      = NULL;
    info.name            = name;
    v5Editor->gameLinks[pos].gameObjectList.append(info);
}

void FunctionTable::RegisterObjectv5_STD(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
    std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
    std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
    std::function<void()> editorDraw, std::function<void()> serialize)
{
    RegisterObjectv5U_STD(sVars, name, entityClassSize, staticClassSize, update, lateUpdate, staticUpdate,
                      draw, create, stageLoad, editorLoad, editorDraw, serialize, NULL);
}
void FunctionTable::RegisterObjectv5U_STD(GameObject **sVars, const char *name, uint entityClassSize, uint staticClassSize,
    std::function<void()> update, std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
    std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
    std::function<void()> editorDraw, std::function<void()> serialize, void (*staticLoad)(GameObject *))
{
    GameObjectInfo info{};
    if (entityClassSize > sizeof(GameEntityBasev1))
        PrintLog("Class exceeds max entity memory: " + QString(name));
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];

    memcpy(info.hash, data, 0x10 * sizeof(byte));
    info.sVars           = sVars;
    info.entityClassSize = entityClassSize;
    info.staticClassSize = staticClassSize;
    info.update          = update;
    info.lateUpdate      = lateUpdate;
    info.staticUpdate    = staticUpdate;
    info.draw            = draw;
    info.create          = create;
    info.stageLoad       = stageLoad;
    info.editorLoad      = editorLoad;
    info.editorDraw      = editorDraw;
    info.serialize       = serialize;
    info.staticLoad      = staticLoad;
    info.name            = name;
    v5Editor->gameLinks.last().gameObjectList.append(info);
}

void FunctionTable::RegisterObjectv5(GameObject **sVars, const char *name, uint entityClassSize,
                                     uint staticClassSize, void (*update)(void),
                                     void (*lateUpdate)(void), void (*staticUpdate)(void),
                                     void (*draw)(void), void (*create)(void *),
                                     void (*stageLoad)(void), void (*editorLoad)(void),
                                     void (*editorDraw)(void), void (*serialize)(void))
{
    RegisterObjectv5U_STD(sVars, name, entityClassSize, staticClassSize, update, lateUpdate, staticUpdate,
                      draw, create, stageLoad, editorLoad, editorDraw, serialize, NULL);
}
void FunctionTable::RegisterObjectv5U(GameObject **sVars, const char *name, uint entityClassSize,
                                      uint staticClassSize, void (*update)(void),
                                      void (*lateUpdate)(void), void (*staticUpdate)(void),
                                      void (*draw)(void), void (*create)(void *),
                                      void (*stageLoad)(void), void (*editorLoad)(void),
                                      void (*editorDraw)(void), void (*serialize)(void),
                                      void (*staticLoad)(void *sVars))
{
    GameObjectInfo info{};
    if (entityClassSize > sizeof(GameEntityBasev1))
        PrintLog("Class exceeds max entity memory: " + QString(name));
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];

    memcpy(info.hash, data, 0x10 * sizeof(byte));
    info.sVars           = sVars;
    info.entityClassSize = entityClassSize;
    info.staticClassSize = staticClassSize;
    info.update          = update;
    info.lateUpdate      = lateUpdate;
    info.staticUpdate    = staticUpdate;
    info.draw            = draw;
    info.create          = create;
    info.stageLoad       = stageLoad;
    info.editorLoad      = editorLoad;
    info.editorDraw      = editorDraw;
    info.serialize       = serialize;
    info.staticLoad      = staticLoad;
    info.name            = name;
    v5Editor->gameLinks.last().gameObjectList.append(info);
}

void FunctionTable::RegisterStaticVariables(GameObject **sVars, const char *name, uint classSize)
{
    if (!v5Editor)
        return;
    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];
    uint hash[4];
    memcpy(hash, data, 0x10 * sizeof(byte));

    allocateStorage(v5Editor->dataStorage, classSize, (void **)sVars, DATASET_STG, true);

    GameObjectInfo info{};
    memcpy(info.hash, data, 0x10 * sizeof(byte));
    info.sVars           = sVars;
    info.entityClassSize = 0;
    info.staticClassSize = classSize;
    info.update          = NULL;
    info.lateUpdate      = NULL;
    info.staticUpdate    = NULL;
    info.draw            = NULL;
    info.create          = NULL;
    info.stageLoad       = NULL;
    info.editorLoad      = NULL;
    info.editorDraw      = NULL;
    info.serialize       = NULL;
    info.staticLoad      = NULL;
    info.name            = name;
    v5Editor->gameLinks.last().gameObjectList.append(info);
}

void FunctionTable::SetEditableVar(byte type, const char *name, byte object, int offset)
{
    if (!v5Editor)
        return;

    QByteArray hash = Utils::getMd5HashByteArray(QString(name));
    for (int i = 0; i < v5Editor->viewer->objects[object].variables.count(); ++i) {
        if (hash == v5Editor->viewer->objects[object].variables[i].hash) {
            v5Editor->viewer->objects[object].variables[i] = VariableInfo(name, type, offset);
            for (auto &entity : v5Editor->viewer->entities) {
                if (entity.type == object) {
                    // if we can transfer values, we should
                    if (entity.variables[i].type <= VAR_BOOL && type <= VAR_BOOL) {
                        int value = 0;
                        switch (entity.variables[i].type) {
                            case VAR_UINT8: value = entity.variables[i].value_uint8; break;
                            case VAR_INT8: value = entity.variables[i].value_int8; break;
                            case VAR_UINT16: value = entity.variables[i].value_uint16; break;
                            case VAR_INT16: value = entity.variables[i].value_int16; break;
                            case VAR_UINT32: value = entity.variables[i].value_uint32; break;
                            case VAR_INT32: value = entity.variables[i].value_int32; break;
                            case VAR_ENUM: value = entity.variables[i].value_enum; break;
                            case VAR_BOOL: value = entity.variables[i].value_bool ? 1 : 0; break;
                        }

                        switch (type) {
                            case VAR_UINT8: entity.variables[i].value_uint8 = value; break;
                            case VAR_INT8: entity.variables[i].value_int8 = value; break;
                            case VAR_UINT16: entity.variables[i].value_uint16 = value; break;
                            case VAR_INT16: entity.variables[i].value_int16 = value; break;
                            case VAR_UINT32: entity.variables[i].value_uint32 = value; break;
                            case VAR_INT32: entity.variables[i].value_int32 = value; break;
                            case VAR_ENUM: entity.variables[i].value_enum = value; break;
                            case VAR_BOOL: entity.variables[i].value_bool = value != 0; break;
                        }
                    }

                    entity.variables[i].type = type;
                }
            }
            return;
        }
    }

    if (QString(name) == "filter") {
        v5Editor->viewer->objects[object].variables.insert(0, VariableInfo(name, type, offset));
        for (auto &entity : v5Editor->viewer->entities) {
            if (entity.type == object) {
                RSDKv5::Scene::VariableValue variable;
                variable.type        = type;
                variable.value_uint8 = 0xFF;
                entity.variables.insert(0, variable);
            }
        }
    }
    else {
        v5Editor->viewer->objects[object].variables.append(VariableInfo(name, type, offset));
        for (auto &entity : v5Editor->viewer->entities) {
            if (entity.type == object) {
                RSDKv5::Scene::VariableValue variable;
                variable.type = type;
                entity.variables.append(variable);
            }
        }
    }
}

void FunctionTable::SetActiveVariable(int objectID, const char *name)
{
    if (!v5Editor)
        return;
    v5Editor->viewer->activeVar    = -1;
    v5Editor->viewer->activeVarObj = -1;

    // invalid obj
    if (objectID <= -1)
        return;

    int v = 0;
    for (auto &var : v5Editor->viewer->objects[objectID].variables) {
        if (var.name == name) {
            v5Editor->viewer->activeVar    = v;
            v5Editor->viewer->activeVarObj = objectID;
            break;
        }
        ++v;
    }
}
void FunctionTable::AddEnumVariable(const char *name)
{
    if (!v5Editor)
        return;

    if (v5Editor->viewer->activeVarObj >= 0) {
        int objectID = v5Editor->viewer->activeVarObj;
        int id       = v5Editor->viewer->activeVar;

        VariableValue value;
        value.name  = name;
        value.value = v5Editor->viewer->objects[objectID].variables[id].values.count();

        v5Editor->viewer->objects[objectID].variables[id].values.append(value);
    }
}

ushort FunctionTable::FindObject(const char *name)
{
    if (!v5Editor)
        return 0;

    QByteArray hashData = Utils::getMd5HashByteArray(QString(name));
    byte data[0x10];
    for (int i = 0; i < 0x10; ++i) data[i] = hashData[i];
    uint hash[4];
    memcpy(hash, data, 0x10 * sizeof(byte));

    for (int o = 0; o < v5Editor->viewer->objects.count(); ++o) {
        GameObjectInfo *info = v5Editor->GetObjectInfo(name);
        if (info) {
            if (info->sVars && *info->sVars) {
                return o;
            }
        }
    }
    return 0;
}

void *FunctionTable::GetEntity(ushort entityID)
{
    if (!v5Editor)
        return NULL;

    for (auto &entity : v5Editor->viewer->entities) {
        if (entity.slotID == entityID) {
            return entity.gameEntity;
        }
    }

    return NULL;
}

int FunctionTable::GetEntitySlot(void *entityPtr)
{
    if (!v5Editor)
        return 0;

    int id = 0;
    for (auto &entity : v5Editor->viewer->entities) {
        if (entity.gameEntity == entityPtr) {
            return id;
        }
        id++;
    }

    return 0;
}

int FunctionTable::GetEntityCount(ushort type, bool32 isActive)
{
    if (!v5Editor)
        return 0;

    if (type >= TYPE_COUNT)
        return 0;
    if (isActive)
        return v5Editor->viewer->typeGroups[type].entries.count();

    int cnt = 0;
    switch (v5Editor->viewer->engineRevision) {
        case 1:
            for (int i = 0; i < ENTITY_COUNT_v5; ++i) {
                if (AS_ENTITY(v5Editor->viewer->gameEntityList, GameEntityv1)[i].classID == type)
                    cnt++;
            }
            break;

        case 2:
            for (int i = 0; i < ENTITY_COUNT_v5; ++i) {
                if (AS_ENTITY(v5Editor->viewer->gameEntityList, GameEntityv2)[i].classID == type)
                    cnt++;
            }
            break;

        default:
        case 3:
            for (int i = 0; i < ENTITY_COUNT_v5; ++i) {
                if (AS_ENTITY(v5Editor->viewer->gameEntityList, GameEntityvU)[i].classID == type)
                    cnt++;
            }
            break;
    }

    return cnt;
}

bool32 FunctionTable::GetActiveEntities(ushort group, void **entity)
{
    if (!v5Editor)
        return false;

    if (group >= TYPEGROUP_COUNT_v5)
        return false;
    if (!entity)
        return false;

    if (*entity) {
        ++v5Editor->viewer->foreachStackPtr->id;
    }
    else {
        v5Editor->viewer->foreachStackPtr++;
        v5Editor->viewer->foreachStackPtr->id = 0;
    }

    void *entityList = v5Editor->viewer->gameEntityList;
    auto *typeGroups = v5Editor->viewer->typeGroups;
    auto *stackPtr   = v5Editor->viewer->foreachStackPtr;

    switch (v5Editor->viewer->engineRevision) {
        case 1:
            for (GameEntityv1 *nextEnt = &AS_ENTITY(
                     entityList,
                     GameEntityv1)[v5Editor->viewer->typeGroups[group].entries[stackPtr->id]];
                 stackPtr->id < typeGroups[group].entries.count(); ++stackPtr->id,
                              nextEnt = &AS_ENTITY(
                                  entityList, GameEntityv1)[typeGroups[group].entries[stackPtr->id]]) {
                if (nextEnt->classID == group) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;

        case 2:
            for (GameEntityv2 *nextEnt = &AS_ENTITY(
                     entityList,
                     GameEntityv2)[v5Editor->viewer->typeGroups[group].entries[stackPtr->id]];
                 stackPtr->id < typeGroups[group].entries.count(); ++stackPtr->id,
                              nextEnt = &AS_ENTITY(
                                  entityList, GameEntityv2)[typeGroups[group].entries[stackPtr->id]]) {
                if (nextEnt->classID == group) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;

        default:
        case 3:
            for (GameEntityvU *nextEnt = &AS_ENTITY(
                     entityList,
                     GameEntityvU)[v5Editor->viewer->typeGroups[group].entries[stackPtr->id]];
                 stackPtr->id < typeGroups[group].entries.count(); ++stackPtr->id,
                              nextEnt = &AS_ENTITY(
                                  entityList, GameEntityvU)[typeGroups[group].entries[stackPtr->id]]) {
                if (nextEnt->classID == group) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;
    }

    v5Editor->viewer->foreachStackPtr--;
    return false;
}
bool32 FunctionTable::GetAllEntities(ushort type, void **entity)
{
    if (!v5Editor)
        return false;

    if (type >= OBJECT_COUNT_v5)
        return false;
    if (!entity)
        return false;

    if (*entity) {
        ++v5Editor->viewer->foreachStackPtr->id;
    }
    else {
        v5Editor->viewer->foreachStackPtr++;
        v5Editor->viewer->foreachStackPtr->id = 0;
    }

    void *entityList = v5Editor->viewer->gameEntityList;
    auto *stackPtr   = v5Editor->viewer->foreachStackPtr;

    switch (v5Editor->viewer->engineRevision) {
        case 1:
            for (GameEntityv1 *nextEnt = &AS_ENTITY(entityList, GameEntityv1)[stackPtr->id];
                 stackPtr->id < ENTITY_COUNT_v5;
                 ++stackPtr->id, nextEnt = &AS_ENTITY(entityList, GameEntityv1)[stackPtr->id]) {
                if (nextEnt->classID == type) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;

        case 2:
            for (GameEntityv2 *nextEnt = &AS_ENTITY(entityList, GameEntityv2)[stackPtr->id];
                 stackPtr->id < ENTITY_COUNT_v5;
                 ++stackPtr->id, nextEnt = &AS_ENTITY(entityList, GameEntityv2)[stackPtr->id]) {
                if (nextEnt->classID == type) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;

        default:
        case 3:
            for (GameEntityvU *nextEnt = &AS_ENTITY(entityList, GameEntityvU)[stackPtr->id];
                 stackPtr->id < ENTITY_COUNT_v5;
                 ++stackPtr->id, nextEnt = &AS_ENTITY(entityList, GameEntityvU)[stackPtr->id]) {
                if (nextEnt->classID == type) {
                    *entity = nextEnt;
                    return true;
                }
            }
            break;
    }

    v5Editor->viewer->foreachStackPtr--;
    return false;
}

void FunctionTable::BreakForeachLoop()
{
    if (!v5Editor)
        return;
    --v5Editor->viewer->foreachStackPtr;
}

bool32 FunctionTable::CheckOnScreen(void *entity, Vector2<int> *range)
{
    if (!entity)
        return false;

    // TODO!
    if (range) { /*
         for (int s = 0; s < cameraCount; ++s) {
             int sx = abs(entity->position.x - cameras[s].position.x);
             int sy = abs(entity->position.y - cameras[s].position.y);
             if (sx <= range->x + cameras[s].offset.x && sy <= range->y + cameras[s].offset.y) {
                 return true;
             }
         }
     }
     else {
         for (int s = 0; s < cameraCount; ++s) {
             int sx = abs(entity->position.x - cameras[s].position.x);
             int sy = abs(entity->position.y - cameras[s].position.y);
             if (sx <= entity->updateRange.x + cameras[s].offset.x && sy <= entity->updateRange.y +
     cameras[s].offset.y) { return true;
             }
         }//*/
    }

    return false;
}
bool32 FunctionTable::CheckPosOnScreen(Vector2<int> *position, Vector2<int> *range)
{
    if (!position || !range)
        return false;

    // TODO!
    /*for (int s = 0; s < cameraCount; ++s) {
        int sx = abs(position->x - cameras[s].position.x);
        int sy = abs(position->y - cameras[s].position.y);
        if (sx <= range->x + cameras[s].offset.x && sy <= range->y + cameras[s].offset.y) {
            return true;
        }
    }*/

    return false;
}

void FunctionTable::PrintLog(int mode, const char *message, ...){
    PrintLog(QString(message));
}
