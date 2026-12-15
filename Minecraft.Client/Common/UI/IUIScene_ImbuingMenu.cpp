// UNCOMPILED (2026-12-15). Cloned from exact IUIScene_GrindstoneMenu.cpp, third input added.
#include "stdafx.h"
#include "IUIScene_ImbuingMenu.h"
#include "../../../Minecraft.World/net.minecraft.world.inventory.h"
#include "../../../Minecraft.World/InputOutputStream.h"
#include "../../../Minecraft.World/net.minecraft.network.packet.h"
#include "../../Minecraft.h"
#include "../../MultiPlayerLocalPlayer.h"
#include "../../ClientConnection.h"

IUIScene_ImbuingMenu::IUIScene_ImbuingMenu()
{
	m_inventory = nullptr;
	m_imbuingMenu = nullptr;
}

IUIScene_AbstractContainerMenu::ESceneSection IUIScene_ImbuingMenu::GetSectionAndSlotInDirection( ESceneSection eSection, ETapState eTapDirection, int *piTargetX, int *piTargetY )
{
	ESceneSection newSection = eSection;
	int xOffset = 0;

	// Find the new section if there is one
	switch( eSection )
	{
	case eSectionImbuingItem:
		if(eTapDirection == eTapStateDown)
		{
			newSection = eSectionImbuingInventory;
			xOffset = IMBUING_SCENE_ITEM_SLOT_DOWN_OFFSET;
		}
		else if(eTapDirection == eTapStateLeft)
		{
			newSection = eSectionImbuingResult;
		}
		else if(eTapDirection == eTapStateRight)
		{
			newSection = eSectionImbuingBook;
		}
		break;
	case eSectionImbuingBook:
		if(eTapDirection == eTapStateDown)
		{
			newSection = eSectionImbuingInventory;
			xOffset = IMBUING_SCENE_BOOK_SLOT_DOWN_OFFSET;
		}
		else if(eTapDirection == eTapStateLeft)
		{
			newSection = eSectionImbuingItem;
		}
		else if(eTapDirection == eTapStateRight)
		{
			newSection = eSectionImbuingGem;
		}
		break;
	case eSectionImbuingGem:
		if(eTapDirection == eTapStateDown)
		{
			newSection = eSectionImbuingInventory;
			xOffset = IMBUING_SCENE_GEM_SLOT_DOWN_OFFSET;
		}
		else if(eTapDirection == eTapStateLeft)
		{
			newSection = eSectionImbuingBook;
		}
		else if(eTapDirection == eTapStateRight)
		{
			newSection = eSectionImbuingResult;
		}
		break;
	case eSectionImbuingResult:
		if(eTapDirection == eTapStateDown)
		{
			newSection = eSectionImbuingInventory;
			xOffset = IMBUING_SCENE_RESULT_SLOT_DOWN_OFFSET;
		}
		else if(eTapDirection == eTapStateLeft)
		{
			newSection = eSectionImbuingGem;
		}
		else if(eTapDirection == eTapStateRight)
		{
			newSection = eSectionImbuingItem;
		}
		break;
	case eSectionImbuingInventory:
		if(eTapDirection == eTapStateDown)
		{
			newSection = eSectionImbuingUsing;
		}
		else if(eTapDirection == eTapStateUp)
		{
			if( *piTargetX <= IMBUING_SCENE_ITEM_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingItem;
			}
			else if( *piTargetX <= IMBUING_SCENE_BOOK_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingBook;
			}
			else if( *piTargetX <= IMBUING_SCENE_GEM_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingGem;
			}
			else
			{
				newSection = eSectionImbuingResult;
			}
		}
		break;
	case eSectionImbuingUsing:
		if(eTapDirection == eTapStateUp)
		{
			newSection = eSectionImbuingInventory;
		}
		else if(eTapDirection == eTapStateDown)
		{
			if( *piTargetX <= IMBUING_SCENE_ITEM_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingItem;
			}
			else if( *piTargetX <= IMBUING_SCENE_BOOK_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingBook;
			}
			else if( *piTargetX <= IMBUING_SCENE_GEM_SLOT_UP_OFFSET)
			{
				newSection = eSectionImbuingGem;
			}
			else
			{
				newSection = eSectionImbuingResult;
			}
		}
		break;
	default:
		assert( false );
		break;
	}

	updateSlotPosition(eSection, newSection, eTapDirection, piTargetX, piTargetY, xOffset);

	return newSection;
}

int IUIScene_ImbuingMenu::getSectionStartOffset(ESceneSection eSection)
{
	int offset = 0;
	switch( eSection )
	{
	case eSectionImbuingItem:
		offset = ImbuingMenu::ITEM_SLOT;
		break;
	case eSectionImbuingBook:
		offset = ImbuingMenu::BOOK_SLOT;
		break;
	case eSectionImbuingGem:
		offset = ImbuingMenu::GEM_SLOT;
		break;
	case eSectionImbuingResult:
		offset = ImbuingMenu::RESULT_SLOT;
		break;
	case eSectionImbuingInventory:
		offset = ImbuingMenu::INV_SLOT_START;
		break;
	case eSectionImbuingUsing:
		offset = ImbuingMenu::USE_ROW_SLOT_START;
		break;
	default:
		assert( false );
		break;
	}
	return offset;
}

bool IUIScene_ImbuingMenu::IsSectionSlotList( ESceneSection eSection )
{
	switch( eSection )
	{
	case eSectionImbuingUsing:
	case eSectionImbuingInventory:
	case eSectionImbuingItem:
	case eSectionImbuingBook:
	case eSectionImbuingGem:
	case eSectionImbuingResult:
		return true;
	}
	return false;
}
