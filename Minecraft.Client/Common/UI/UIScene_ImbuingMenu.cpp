// UNCOMPILED (2026-12-15). Cloned from exact UIScene_GrindstoneMenu.cpp, third input + imbuing label/cross.
#include "stdafx.h"
#include "UI.h"
#include "../../../Minecraft.World/net.minecraft.world.inventory.h"
#include "../../../Minecraft.World/net.minecraft.world.level.tile.entity.h"
#include "MultiPlayerLocalPlayer.h"
#include "../../Minecraft.h"
#include "../../../Minecraft.World/ImbuingMenu.h"
#include "../../../Minecraft.World/net.minecraft.world.item.h"	// HtmlString
#include "../../../Minecraft.World/net.minecraft.world.item.enchantment.h"
#include "UIScene_ImbuingMenu.h"

UIScene_ImbuingMenu::UIScene_ImbuingMenu(int iPad, void *_initData, UILayer *parentLayer) : UIScene_AbstractContainerMenu(iPad, parentLayer)
{

	// Setup all the Iggy references we need for this scene
	initialiseMovie();

	m_showingCross = false;
	m_costLabelValid = false;
	m_lastCostExpensive = false;

	// The movie is a copy of Anvil's: its title label is still called "AnvilText"...
	m_labelImbuing.init( app.GetString(IDS_TILE_IMBUING_TABLE) );

	// ...and it still contains Anvil's rename box, which the imbuing has no use for.
	hideUnusedControls();

	ImbuingScreenInput *initData = static_cast<ImbuingScreenInput *>(_initData);
	m_inventory = initData->inventory;

	Minecraft *pMinecraft = Minecraft::GetInstance();

	// UIScene_AbstractContainerMenu::handleDestroy() hands m_previousTutorialState
	// back to the tutorial when the menu closes, so it MUST hold a real value
	// (it is an uninitialised member of the base class). There is no
	// imbuing-specific tutorial state -- Anvil switches to
	// e_Tutorial_State_Anvil_Menu here -- so just remember the current state;
	// restoring it on close is then a no-op.
	m_previousTutorialState = e_Tutorial_State_Gameplay;
	if( pMinecraft->localgameModes[iPad] != nullptr )
	{
		TutorialMode *gameMode = static_cast<TutorialMode *>(pMinecraft->localgameModes[iPad]);
		m_previousTutorialState = gameMode->getTutorial()->getCurrentState();
	}

	// (Anvil also sets a Rich Presence context here; the constant for a
	// imbuing doesn't exist. Optional polish, not needed for the menu.)

	m_imbuingMenu = new ImbuingMenu( initData->inventory, initData->level, initData->x, initData->y, initData->z );
	m_imbuingMenu->addSlotListener(this);

	Initialize( iPad, m_imbuingMenu, true, ImbuingMenu::INV_SLOT_START, eSectionImbuingUsing, eSectionImbuingMax );

	m_slotListItem.addSlots(ImbuingMenu::ITEM_SLOT, 1);
	m_slotListBook.addSlots(ImbuingMenu::BOOK_SLOT, 1);
	m_slotListGem.addSlots(ImbuingMenu::GEM_SLOT, 1);
	m_slotListResult.addSlots(ImbuingMenu::RESULT_SLOT, 1);

	// Put the movie's cost label / cross into a known (empty) state, as Anvil's constructor does.
	setCostLabel(L"", false);

	if(initData) delete initData;

	setIgnoreInput(false);
}

wstring UIScene_ImbuingMenu::getMoviePath()
{
	if(app.GetLocalPlayerCount() > 1)
	{
		return L"ImbuingMenuSplit";
	}
	else
	{
		return L"ImbuingMenu";
	}
}

void UIScene_ImbuingMenu::handleReload()
{
	Initialize( m_iPad, m_menu, true, ImbuingMenu::INV_SLOT_START, eSectionImbuingUsing, eSectionImbuingMax  );

	m_slotListItem.addSlots(ImbuingMenu::ITEM_SLOT, 1);
	m_slotListBook.addSlots(ImbuingMenu::BOOK_SLOT, 1);
	m_slotListGem.addSlots(ImbuingMenu::GEM_SLOT, 1);
	m_slotListResult.addSlots(ImbuingMenu::RESULT_SLOT, 1);

	// The movie was re-created, so re-apply everything we changed on it.
	m_showingCross = false;
	m_costLabelValid = false;
	hideUnusedControls();
}

void UIScene_ImbuingMenu::tick()
{
	UIScene_AbstractContainerMenu::tick();

	updateCostLabel();
	handleTick();
}

void UIScene_ImbuingMenu::hideUnusedControls()
{
	// UIControl::setVisible() ignores a request that matches its cached state,
	// and after a movie reload the cache says "hidden" while the fresh movie
	// shows the box again -- so flip it on and back off to be sure the call
	// always reaches Iggy.
	m_hiddenNameInput.setVisible(true);
	m_hiddenNameInput.setVisible(false);
}

void UIScene_ImbuingMenu::updateCostLabel()
{
	if(m_imbuingMenu == nullptr) return;

	wstring costString = L"";
	bool cannotAfford = false;

	// No XP cost: the label names what the result becomes (synced from the
	// server via ImbuingMenu container data 0/1, and also recomputed locally
	// when the client menu creates the result), and the red cross shows when
	// all three inputs are present but make no imbuing.
	Slot *resultSlot = m_imbuingMenu->getSlot(ImbuingMenu::RESULT_SLOT);
	bool hasResult = resultSlot != nullptr && resultSlot->hasItem();
	if(hasResult && m_imbuingMenu->resultEnchantId >= 0
		&& static_cast<unsigned int>(m_imbuingMenu->resultEnchantId) < Enchantment::enchantments.length)
	{
		Enchantment *enchantment = Enchantment::enchantments[m_imbuingMenu->resultEnchantId];
		if(enchantment != nullptr)
		{
			costString = enchantment->getFullname(m_imbuingMenu->resultLevel).text;
		}
	}

	bool allInputs = m_imbuingMenu->getSlot(ImbuingMenu::ITEM_SLOT)->hasItem()
		&& m_imbuingMenu->getSlot(ImbuingMenu::BOOK_SLOT)->hasItem()
		&& m_imbuingMenu->getSlot(ImbuingMenu::GEM_SLOT)->hasItem();
	cannotAfford = allInputs && !hasResult;

	if(!m_costLabelValid || cannotAfford != m_lastCostExpensive || costString != m_lastCostString)
	{
		// Movie ABC: SetCostLabel(text,true)=green, false=red (empty hides
		// both). Valid label is green; invalid state is empty label + cross.
		setCostLabel(costString, true);
		m_lastCostString = costString;
		m_lastCostExpensive = cannotAfford;
		m_costLabelValid = true;
	}

	showCross(cannotAfford);
}

void UIScene_ImbuingMenu::setCostLabel(const wstring &label, bool canAfford)
{
	if (!getMovie()) return;

	IggyDataValue result;
	IggyDataValue value[2];

	IggyStringUTF16 stringVal;
	stringVal.string = (IggyUTF16*)label.c_str();
	stringVal.length = label.length();
	value[0].type = IGGY_DATATYPE_string_UTF16;
	value[0].string16 = stringVal;

	value[1].type = IGGY_DATATYPE_boolean;
	value[1].boolval = canAfford;
	IggyResult out = IggyPlayerCallMethodRS ( getMovie() , &result, IggyPlayerRootPath( getMovie() ), m_funcSetCostLabel , 2 , value );
}

void UIScene_ImbuingMenu::showCross(bool show)
{
	if(m_showingCross != show)
	{
		if (!getMovie()) return;

		IggyDataValue result;
		IggyDataValue value[1];

		value[0].type = IGGY_DATATYPE_boolean;
		value[0].boolval = show;
		IggyResult out = IggyPlayerCallMethodRS ( getMovie() , &result, IggyPlayerRootPath( getMovie() ), m_funcShowRedCross , 1 , value );

		m_showingCross = show;
	}
}

int UIScene_ImbuingMenu::getSectionColumns(ESceneSection eSection)
{
	int cols = 0;
	switch( eSection )
	{
	case eSectionImbuingItem:
		cols = 1;
		break;
	case eSectionImbuingBook:
		cols = 1;
		break;
	case eSectionImbuingGem:
		cols = 1;
		break;
	case eSectionImbuingResult:
		cols = 1;
		break;
	case eSectionImbuingInventory:
		cols = 9;
		break;
	case eSectionImbuingUsing:
		cols = 9;
		break;
	default:
		assert( false );
		break;
	}
	return cols;
}

int UIScene_ImbuingMenu::getSectionRows(ESceneSection eSection)
{
	int rows = 0;
	switch( eSection )
	{
	case eSectionImbuingItem:
		rows = 1;
		break;
	case eSectionImbuingBook:
		rows = 1;
		break;
	case eSectionImbuingGem:
		rows = 1;
		break;
	case eSectionImbuingResult:
		rows = 1;
		break;
	case eSectionImbuingInventory:
		rows = 3;
		break;
	case eSectionImbuingUsing:
		rows = 1;
		break;
	default:
		assert( false );
		break;
	}
	return rows;
}

void UIScene_ImbuingMenu::GetPositionOfSection( ESceneSection eSection, UIVec2D* pPosition )
{
	switch( eSection )
	{
	case eSectionImbuingItem:
		pPosition->x = m_slotListItem.getXPos();
		pPosition->y = m_slotListItem.getYPos();
		break;
	case eSectionImbuingBook:
		pPosition->x = m_slotListBook.getXPos();
		pPosition->y = m_slotListBook.getYPos();
		break;
	case eSectionImbuingGem:
		pPosition->x = m_slotListGem.getXPos();
		pPosition->y = m_slotListGem.getYPos();
		break;
	case eSectionImbuingResult:
		pPosition->x = m_slotListResult.getXPos();
		pPosition->y = m_slotListResult.getYPos();
		break;
	case eSectionImbuingInventory:
		pPosition->x = m_slotListInventory.getXPos();
		pPosition->y = m_slotListInventory.getYPos();
		break;
	case eSectionImbuingUsing:
		pPosition->x = m_slotListHotbar.getXPos();
		pPosition->y = m_slotListHotbar.getYPos();
		break;
	default:
		assert( false );
		break;
	}
}

void UIScene_ImbuingMenu::GetItemScreenData( ESceneSection eSection, int iItemIndex, UIVec2D* pPosition, UIVec2D* pSize )
{
	UIVec2D sectionSize;

	switch( eSection )
	{
	case eSectionImbuingItem:
		sectionSize.x = m_slotListItem.getWidth();
		sectionSize.y = m_slotListItem.getHeight();
		break;
	case eSectionImbuingBook:
		sectionSize.x = m_slotListBook.getWidth();
		sectionSize.y = m_slotListBook.getHeight();
		break;
	case eSectionImbuingGem:
		sectionSize.x = m_slotListGem.getWidth();
		sectionSize.y = m_slotListGem.getHeight();
		break;
	case eSectionImbuingResult:
		sectionSize.x = m_slotListResult.getWidth();
		sectionSize.y = m_slotListResult.getHeight();
		break;
	case eSectionImbuingInventory:
		sectionSize.x = m_slotListInventory.getWidth();
		sectionSize.y = m_slotListInventory.getHeight();
		break;
	case eSectionImbuingUsing:
		sectionSize.x = m_slotListHotbar.getWidth();
		sectionSize.y = m_slotListHotbar.getHeight();
		break;
	default:
		assert( false );
		break;
	}

	if(IsSectionSlotList(eSection))
	{
		int rows = getSectionRows(eSection);
		int cols = getSectionColumns(eSection);

		pSize->x = sectionSize.x/cols;
		pSize->y = sectionSize.y/rows;

		int itemCol = iItemIndex % cols;
		int itemRow = iItemIndex/cols;

		pPosition->x = itemCol * pSize->x;
		pPosition->y = itemRow * pSize->y;
	}
	else
	{
		GetPositionOfSection(eSection, pPosition);
		pSize->x = sectionSize.x;
		pSize->y = sectionSize.y;
	}
}

void UIScene_ImbuingMenu::setSectionSelectedSlot(ESceneSection eSection, int x, int y)
{
	int cols = getSectionColumns(eSection);

	int index = (y * cols) + x;

	UIControl_SlotList *slotList = nullptr;
	switch( eSection )
	{
	case eSectionImbuingItem:
		slotList = &m_slotListItem;
		break;
	case eSectionImbuingBook:
		slotList = &m_slotListBook;
		break;
	case eSectionImbuingGem:
		slotList = &m_slotListGem;
		break;
	case eSectionImbuingResult:
		slotList = &m_slotListResult;
		break;
	case eSectionImbuingInventory:
		slotList = &m_slotListInventory;
		break;
	case eSectionImbuingUsing:
		slotList = &m_slotListHotbar;
		break;
	default:
		assert( false );
		break;
	}

	slotList->setHighlightSlot(index);
}

UIControl *UIScene_ImbuingMenu::getSection(ESceneSection eSection)
{
	UIControl *control = nullptr;
	switch( eSection )
	{
	case eSectionImbuingItem:
		control = &m_slotListItem;
		break;
	case eSectionImbuingBook:
		control = &m_slotListBook;
		break;
	case eSectionImbuingGem:
		control = &m_slotListGem;
		break;
	case eSectionImbuingResult:
		control = &m_slotListResult;
		break;
	case eSectionImbuingInventory:
		control = &m_slotListInventory;
		break;
	case eSectionImbuingUsing:
		control = &m_slotListHotbar;
		break;
	default:
		assert( false );
		break;
	}
	return control;
}
