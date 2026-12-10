#include <libultraship/bridge/resourcebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"
#include "2s2h/Enhancements/FrameInterpolation/FrameInterpolation.h"

extern "C" {
#include "macros.h"
#include "functions.h"
#include "variables.h"
#include "objects/object_link_child/object_link_child.h"
extern PlayerAgeProperties sPlayerAgeProperties[PLAYER_FORM_MAX];
extern Color_RGB8 sPlayerBottleColors[PLAYER_BOTTLE_MAX];
}

// Makes human Link play like the adult Link model from Ocarina of Time when that model is installed as a mod
// (`mods/kg_adult_link*.o2r`). Nothing changes without it.
//
// Fierce Deity is already OoT's adult Link drawn 1.5 times bigger: his ledge heights, leg lengths, voice and
// footsteps all come from adult Link. Adult Link uses the same values, shrunk back to normal size.

// Only present in the adult Link model mod
#define ADULT_MODEL_MARKER "objects/kg_adult_link/gLinkAdultSkel"

// The Master Sword's reach in OoT
#define MASTER_SWORD_LENGTH 4000.0f
// Adult Link's run speed in OoT (MM's human Link uses 550)
#define ADULT_RUN_SPEED_LIMIT 600

// OoT adult Link's own models, from the mod
#define ADULT_DL(name) static const char name[] = "__OTR__objects/kg_adult_link/" #name
ADULT_DL(gLinkAdultLeftArmOutNearDL);
ADULT_DL(gLinkAdultRightArmOutNearDL);
ADULT_DL(gLinkAdultRightHandOutNearDL);
ADULT_DL(gLinkAdultRightShoulderNearDL);
ADULT_DL(gLinkAdultRightHandHoldingBowFirstPersonDL);
ADULT_DL(gLinkAdultRightHandHoldingHookshotFarDL);
ADULT_DL(gLinkAdultBottleDL);
ADULT_DL(gLinkAdultBowStringDL);

// Where OoT anchors adult Link's bowstring on the bow, in the right hand's space
static const Vec3f kAdultBowStringPos = { 0.0f, -360.4f, 0.0f };

static bool IsAdultLinkModel() {
    return ResourceGetIsCustomByName(gLinkHumanSkel) && ResourceGetIsCustomByName(ADULT_MODEL_MARKER);
}

static bool IsAdultLink(Player* player) {
    return (player->actor.id == ACTOR_PLAYER) && (player->transformation == PLAYER_FORM_HUMAN) && IsAdultLinkModel();
}

static PlayerAgeProperties* GetAdultAgeProperties() {
    static PlayerAgeProperties sAdult;
    static bool sBuilt = false;

    if (!sBuilt) {
        sBuilt = true;
        sAdult = sPlayerAgeProperties[PLAYER_FORM_FIERCE_DEITY];

        const f32 shrink = 1.0f / 1.5f;
        sAdult.ceilingCheckHeight *= shrink;
        sAdult.unk_08 *= shrink; // how far the animations move Link's body
        sAdult.unk_0C *= shrink;
        sAdult.unk_10 *= shrink;
        sAdult.unk_14 *= shrink;
        sAdult.unk_18 *= shrink;
        sAdult.unk_1C *= shrink;
        sAdult.unk_20 *= shrink;
        sAdult.unk_24 *= shrink;
        sAdult.unk_28 *= shrink;
        sAdult.unk_2C *= shrink;
        sAdult.unk_30 *= shrink;
        sAdult.wallCheckRadius *= shrink;
        sAdult.unk_3C *= shrink;
        sAdult.unk_40 *= shrink;
        sAdult.unk_98 *= shrink;
        sAdult.unk_9C *= shrink;
        // shadowScale and unk_34 are the same for Fierce Deity and adult Link
    }

    return &sAdult;
}

void RegisterAdultLink() {
    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_AGE_PROPERTIES, {
        Player* player = va_arg(args, Player*);

        if (IsAdultLink(player)) {
            player->ageProperties = GetAdultAgeProperties();
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_LEG_FORM, {
        Player* player = va_arg(args, Player*);
        PlayerTransformation* form = va_arg(args, PlayerTransformation*);

        // Fierce Deity's legs are adult Link's legs
        if (IsAdultLink(player)) {
            *form = PLAYER_FORM_FIERCE_DEITY;
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_DOOR_FORM, {
        Player* player = va_arg(args, Player*);
        PlayerTransformation* form = va_arg(args, PlayerTransformation*);

        // Fierce Deity opens doors with OoT's adult Link animation, and the door swings at adult height
        if (IsAdultLink(player)) {
            *form = PLAYER_FORM_FIERCE_DEITY;
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_HEIGHT_FORM, {
        Player* player = va_arg(args, Player*);
        PlayerTransformation* form = va_arg(args, PlayerTransformation*);

        // Zora Link is as tall as adult Link (68, the same height OoT gives adult Link), so the camera sits like his
        if (IsAdultLink(player)) {
            *form = PLAYER_FORM_ZORA;
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_RUN_SPEED_LIMIT, {
        Player* player = va_arg(args, Player*);
        PlayerBoots boots = (PlayerBoots)va_arg(args, int);
        s16* speedLimit = va_arg(args, s16*);

        if (IsAdultLink(player) && (boots == PLAYER_BOOTS_HYLIAN)) {
            *speedLimit = ADULT_RUN_SPEED_LIMIT;
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_FIRST_PERSON_LIMB_DL, {
        Player* player = va_arg(args, Player*);
        s32 limbIndex = va_arg(args, s32);
        Gfx** dList = va_arg(args, Gfx**);

        if (!IsAdultLink(player)) {
            return;
        }

        // The arms OoT draws for adult Link while aiming the bow or hookshot. OoT's names for the arms are swapped
        // compared to the limbs they are drawn on.
        switch (limbIndex) {
            case PLAYER_LIMB_LEFT_FOREARM:
                *dList = (Gfx*)gLinkAdultRightArmOutNearDL;
                break;
            case PLAYER_LIMB_LEFT_HAND:
                *dList = (Gfx*)gLinkAdultRightHandOutNearDL;
                break;
            case PLAYER_LIMB_RIGHT_SHOULDER:
                *dList = (Gfx*)gLinkAdultRightShoulderNearDL;
                break;
            case PLAYER_LIMB_RIGHT_FOREARM:
                *dList = (Gfx*)gLinkAdultLeftArmOutNearDL;
                break;
            case PLAYER_LIMB_RIGHT_HAND:
                *dList = Player_IsHoldingHookshot(player) ? (Gfx*)gLinkAdultRightHandHoldingHookshotFarDL
                                                          : (Gfx*)gLinkAdultRightHandHoldingBowFirstPersonDL;
                break;
            default:
                break;
        }
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_PLAYER_BOW_STRING, {
        Player* player = va_arg(args, Player*);
        Gfx** dList = va_arg(args, Gfx**);
        Vec3f* pos = va_arg(args, Vec3f*);

        // The adult bow is a different model, its string sits elsewhere
        if (IsAdultLink(player)) {
            *dList = (Gfx*)gLinkAdultBowStringDL;
            *pos = kAdultBowStringPos;
        }
    });

    REGISTER_VB_SHOULD(VB_PLAY_CHILD_CHEST_OPEN_SFX, {
        Player* player = va_arg(args, Player*);

        // Adult Link opens big chests with OoT's adult animation, which has no hop up to the chest
        if (IsAdultLink(player)) {
            *should = false;
        }
    });

    REGISTER_VB_SHOULD(VB_DRAW_PLAYER_HELD_BOTTLE, {
        Player* player = va_arg(args, Player*);
        PlayState* play = va_arg(args, PlayState*);
        PlayerBottle bottle = (PlayerBottle)va_arg(args, int);

        if (!IsAdultLink(player)) {
            return;
        }

        // OoT's adult bottle is one model, tinted by the color of what is inside
        Color_RGB8* color = &sPlayerBottleColors[bottle];

        OPEN_DISPS(play->state.gfxCtx);
        gDPSetEnvColor(POLY_XLU_DISP++, color->r, color->g, color->b, 0);
        gSPDisplayList(POLY_XLU_DISP++, (Gfx*)gLinkAdultBottleDL);
        CLOSE_DISPS(play->state.gfxCtx);

        *should = false;
    });

    REGISTER_VB_SHOULD(VB_OVERRIDE_MELEE_WEAPON_LENGTH, {
        Player* player = va_arg(args, Player*);
        f32* length = va_arg(args, f32*);

        // Every one-handed sword is drawn as the Master Sword, so it reaches as far as the Master Sword does
        if (IsAdultLink(player)) {
            PlayerMeleeWeapon weapon = Player_GetMeleeWeaponHeld(player);
            if ((weapon == PLAYER_MELEEWEAPON_SWORD_KOKIRI) || (weapon == PLAYER_MELEEWEAPON_SWORD_RAZOR) ||
                (weapon == PLAYER_MELEEWEAPON_SWORD_GILDED)) {
                *length = MASTER_SWORD_LENGTH;
            }
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterAdultLink, {});
