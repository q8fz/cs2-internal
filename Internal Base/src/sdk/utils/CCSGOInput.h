#pragma once
#define NOMINMAX
#include <Windows.h>
#include <stdint.h>
#include <limits>
#include <string>
#include "Utils.h"

#define MULTIPLAYER_BACKUP 150

enum ECommandButtons : uint64_t
{
	IN_ATTACK = (1ULL << 0),
	IN_JUMP = (1ULL << 1),
	IN_DUCK = (1ULL << 2),
	IN_FORWARD = (1ULL << 3),
	IN_BACK = (1ULL << 4),
	IN_USE = (1ULL << 5),
	IN_CANCEL = (1ULL << 6),
	IN_LEFT = (1ULL << 7),
	IN_RIGHT = (1ULL << 8),
	IN_MOVELEFT = (1ULL << 9),
	IN_MOVERIGHT = (1ULL << 10),
	IN_SECOND_ATTACK = (1ULL << 11),
	IN_RUN = (1ULL << 12),
	IN_RELOAD = (1ULL << 13),
	IN_LEFT_ALT = (1ULL << 14),
	IN_RIGHT_ALT = (1ULL << 15),
	IN_SCORE = (1ULL << 16),
	IN_SPEED = (1ULL << 17),
	IN_WALK = (1ULL << 18),
	IN_ZOOM = (1ULL << 19),
	IN_FIRST_WEAPON = (1ULL << 20),
	IN_SECOND_WEAPON = (1ULL << 21),
	IN_BULLRUSH = (1ULL << 22),
	IN_FIRST_GRENADE = (1ULL << 23),
	IN_SECOND_GRENADE = (1ULL << 24),
	IN_MIDDLE_ATTACK = (1ULL << 25),
	IN_USE_OR_RELOAD = (1ULL << 26)
};

template <typename T>
struct RepeatedPtrField_t
{
	struct Rep_t
	{
		int nAllocatedSize;
		T* tElements[((std::numeric_limits<int>::max)() - 2 * sizeof(int)) / sizeof(void*)];
	};

	void* pArena;
	int nCurrentSize;
	int nTotalSize;
	Rep_t* pRep;
};

class CBasePB
{
public:
	std::byte pad01[0x8];
	std::uint32_t nHasBits; // 0x8
	std::uint64_t nCachedBits; // 0xC
};

class CMsgQAngle : public CBasePB
{
public:
	QAngle angValue;
};

class CMsgVector : public CBasePB
{
public:
	void* vecValue; // 0x18
};

class CCSGOInterpolationInfoPB : public CBasePB
{
public:
	float flFraction;
};

class CCSGOInputHistoryEntryPB : public CBasePB
{
public:
	CMsgQAngle* pViewAngles; // 0x18
	CMsgVector* pShootPosition; // 0x20
	CMsgVector* pTargetHeadPositionCheck; // 0x28
	CMsgVector* pTargetAbsPositionCheck; // 0x30
	CMsgQAngle* pTargetAngPositionCheck; // 0x38
	CCSGOInterpolationInfoPB* cl_interp; // 0x40
	CCSGOInterpolationInfoPB* sv_interp0; // 0x48
	CCSGOInterpolationInfoPB* sv_interp1; // 0x50
	CCSGOInterpolationInfoPB* player_interp; // 0x58
	int nRenderTickCount; // 0x60
	float flRenderTickFraction; // 0x64
	int nPlayerTickCount; // 0x68
	float flPlayerTickFraction; // 0x6C
	int nFrameNumber; // 0x70
	int nTargetEntIndex; // 0x74
};

struct CInButtonStatePB : CBasePB
{
	std::uint64_t nValue;
	std::uint64_t nValueChanged;
	std::uint64_t nValueScroll;
};

struct CSubtickMoveStep : CBasePB
{
public:
	std::uint64_t nButton;
	bool bPressed;
	float flWhen;
	float flAnalogForwardDelta;
	float flAnalogLeftDelta;
};

class CBaseUserCmdPB : public CBasePB
{
public:
	RepeatedPtrField_t<CSubtickMoveStep> subtickMovesField; //0x18
	std::string* strMoveCrc; //0x30
	CInButtonStatePB* pInButtonState; //0x38
	CMsgQAngle* pViewAngles;
	std::int32_t nLegacyCommandNumber;
	std::int32_t nClientTick;
	float flForwardMove;
	float flSideMove;
	float flUpMove;
	std::int32_t nImpulse;
	std::int32_t nWeaponSelect;
	std::int32_t nRandomSeed;
	std::int32_t nMousedX;
	std::int32_t nMousedY;
	std::uint32_t nConsumedServerAngleChanges;
	std::int32_t nCmdFlags;
	std::uint32_t nPawnEntityHandle;
};

class CCSGOUserCmdPB
{
public:
	std::uint32_t nHasBits; //0x0
	std::uint64_t nCachedSize; //0x4
	RepeatedPtrField_t<CCSGOInputHistoryEntryPB> inputHistoryField; //0xC
	CBaseUserCmdPB* pBaseCmd; //0x14
	bool bLeftHandDesired; //0x1C
	bool bIsPredictingBodyShotFX;
	bool bIsPredictingHeadShotFX;
	bool bIsPredictingKillRagdolls;
	std::int32_t nAttack3StartHistoryIndex; //0x20
	std::int32_t nAttack1StartHistoryIndex; //0x24
	std::int32_t nAttack2StartHistoryIndex; //0x28
};

struct CInButtonState
{
public:
	std::byte pad01[0x8];
	std::uint64_t nValue; // 0x8
	std::uint64_t nValueChanged; // 0x10
	std::uint64_t nValueScroll; // 0x18
};

class CUserCmd
{
public:
	std::byte pad01[0x8];
	std::byte pad02[0x10];
	CCSGOUserCmdPB csgoUserCmd; // 0x18
	CInButtonState nButtons; // 0x58
	std::byte pad03[0x20];

	CCSGOInputHistoryEntryPB* GetInputHistoryEntry(int nIndex)
	{
		if (!csgoUserCmd.inputHistoryField.pRep || nIndex >= csgoUserCmd.inputHistoryField.pRep->nAllocatedSize || nIndex >= csgoUserCmd.inputHistoryField.nCurrentSize)
			return nullptr;

		return csgoUserCmd.inputHistoryField.pRep->tElements[nIndex];
	}

	bool IsButtonPressed(uint64_t button) const
	{
		if (!csgoUserCmd.pBaseCmd || !csgoUserCmd.pBaseCmd->pInButtonState)
			return false;

		return csgoUserCmd.pBaseCmd->pInButtonState->nValue & button;
	}
};

class CCSGOInput
{
public:
	char pad_0000[0x228]; //0x0000
	bool block_shot; //0x0228
	bool in_thirdperson; //0x0229
	char pad_022A[0x6]; //0x022A
	Vector third_person_angles; //0x0230
	char pad_023C[0x14]; //0x023C
	uint64_t button_pressed; //0x0250
	uint64_t mouse_button_pressed; //0x0258
	uint64_t button_un_pressed; //0x0260
	uint64_t keyboard_copy; //0x0268
	float forward_move; //0x0270
	float left_move; //0x0274
	float up_move; //0x0278
	int mouse_delta_x; //0x027C
	int mouse_delta_y; //0x0280
	int32_t subtick_count; //0x0284
	void* subticks[0xC]; //0x0288
	QAngle view_angles; //0x03A8
	int32_t target_entity_index; //0x03B4
	char pad_03B8[0x258]; //0x03B8
};
