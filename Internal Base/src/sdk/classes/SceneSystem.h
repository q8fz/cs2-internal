#pragma once
#include <cstdint>
#include "../utils/Vector.h"

// --- Forum Provided Structs ---

struct Ray_t 
{
	struct line_t
	{
		Vector start_offset {};
		float radius {};
 
		line_t( ) = default;
	};
 
	struct sphere_t
	{
		Vector center {};
		float radius {};
 
		sphere_t( ) = default;
	};
 
	struct hull_t
	{
		Vector mins {};
		Vector maxs {};
 
		hull_t( ) = default;
	};
 
	struct capsule_t
	{
		Vector center[ 2 ] {};
		float radius {};
 
		capsule_t( ) = default;
	};
 
	struct mesh_t
	{
		Vector mins {};
		Vector maxs {};
		const Vector* vertecies {};
		int num_vertecies {};
 
		mesh_t( ) = default;
	};
 
	union
	{
		line_t line {};
		sphere_t sphere;
		hull_t hull;
		capsule_t capsule;
		mesh_t mesh;
	};
 
	Ray_t( )
	{
		type = 0; // RAY_TYPE_LINE
		line.start_offset = {};
		line.radius = 0.f;
	}
 
	void InitHull( const Vector& mins, const Vector& maxs )
	{
		type = 1; // RAY_TYPE_HULL
		hull.mins = mins;
		hull.maxs = maxs;
	}
 
    void Init(const Vector& start, const Vector& end) {
        type = 0;
        line.start_offset = start; // Compatibility for Aimbot.cpp
    }

public:
	int type;
};

struct c_aggregate_object_data
{
public:
	char pad_0000[4]; //0x0000
	int count; //0x0004
	char pad_0008[40]; //0x0008
	int index; //0x0030
}; //Size: 0x0034
 
struct c_aggregate_object_array
{
public:
	void* object; //0x0000
	c_aggregate_object_data* data; //0x0008
};

// ------------------------------

class CAggregateSceneObjectDataWorld {
private:
    char pad_0000[0x38]; // 0x0
public:
    unsigned char r; // 0x38
    unsigned char g; // 0x39
    unsigned char b; // 0x3A
private:
    char pad_0038[0x9];
};

struct LightDataQueue_t {
    void* light_data;
};

class ISceneSystem {
public:
    char pad_0000[0x8]; 
    LightDataQueue_t* light_data_queue;
};

struct GameTrace_t
{
public:
    GameTrace_t() = default;
 
    void* m_pSurface;                   // 0x00
    void* m_pHitEntity;                 // 0x08
    void* m_pHitboxData;                // 0x10
    uint8_t pad0[0x40 - 0x18];          // 0x18
 
    uint32_t m_uContents;               // 0x40
    uint8_t pad1[0x78 - 0x44];          // 0x44
 
    Vector m_vecStartPos;             // 0x78
    Vector m_vecEndPos;               // 0x84
    Vector m_vecNormal;               // 0x90
    Vector m_vecPosition;             // 0x9C
 
    uint8_t pad2[0xAC - 0xA8];          // 0xA8
 
    float m_flFraction;                 // 0xAC
    uint8_t pad3[0xB6 - 0xB0];          // 0xB0
 
    bool m_bAllSolid;                   // 0xB6
    uint8_t pad4[0x110 - 0xB7];         // 0xB7
};

struct RnQueryShapeAttr_t
{
    uint64_t m_nInteractsWith;               // 0x0
    uint64_t m_nInteractsExclude;            // 0x8
    uint64_t m_nInteractsAs;                 // 0x10
    uint32_t m_nEntityIdsToIgnore[2];        // 0x18
    uint32_t m_nOwnerIdsToIgnore[2];         // 0x20
    uint16_t m_nHierarchyIds[2];             // 0x28
    uint16_t m_nIncludedDetailLayers;        // 0x2c
    uint8_t  m_nTargetDetailLayer;           // 0x2e
    uint8_t  m_nObjectSetMask;               // 0x2f
    uint8_t  m_nObjectGroup;                 // 0x30
    uint8_t  m_nFlags;                       // 0x31
    uint8_t  pad[6];                         // 0x32
};

struct TraceFilter_t
{
    void* m_vftable;            // 0x0
    RnQueryShapeAttr_t m_nShapeAttr;         // 0x8
    bool               m_bIterateEntities;   // 0x40
    uint8_t            pad[7];               // 0x41
};

class CGameTraceManager {
public:
    bool TraceShape(Ray_t* ray, const Vector& start, const Vector& end, TraceFilter_t* filter, GameTrace_t* out);
};
