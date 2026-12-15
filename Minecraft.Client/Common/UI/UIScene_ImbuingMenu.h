// UNCOMPILED (2026-12-15). Cloned from exact UIScene_GrindstoneMenu.h.
#pragma once

#include "UIScene_AbstractContainerMenu.h"
#include "IUIScene_ImbuingMenu.h"

class UIScene_ImbuingMenu : public UIScene_AbstractContainerMenu, public IUIScene_ImbuingMenu
{
public:
	UIScene_ImbuingMenu(int iPad, void *initData, UILayer *parentLayer);

	virtual EUIScene getSceneType() { return eUIScene_ImbuingMenu;}

protected:
	UIControl_SlotList m_slotListItem, m_slotListBook, m_slotListGem, m_slotListResult;

	// ImbuingMenu*.swf are derived from the Anvil/Grindstone movie, so elements
	// keep their Anvil names, plus the new third input:
	//   "Ingredient" / "Ingredient2" / "Ingredient3" - item / book / Hallowed Gem
	//   "Result", "AnvilText" (title, re-labelled), "AnvilTextInput" (hidden)
	// and the movie's SetCostLabel / ShowRedCross show the imbued enchantment
	// or the red cross for three inputs that make no imbuing. Nothing may be
	// deleted from the Panel sprite: the Panel class assigns to its children.
	UIControl_Label m_labelImbuing;
	UIControl m_hiddenNameInput;

	IggyName m_funcShowRedCross, m_funcSetCostLabel;

	bool m_showingCross;
	bool m_costLabelValid;
	bool m_lastCostExpensive;
	wstring m_lastCostString;

	UI_BEGIN_MAP_ELEMENTS_AND_NAMES(UIScene_AbstractContainerMenu)
		UI_BEGIN_MAP_CHILD_ELEMENTS( m_controlMainPanel )
			UI_MAP_ELEMENT( m_slotListItem, "Ingredient")
			UI_MAP_ELEMENT( m_slotListBook, "Ingredient2")
			UI_MAP_ELEMENT( m_slotListGem, "Ingredient3")
			UI_MAP_ELEMENT( m_slotListResult, "Result")
			UI_MAP_ELEMENT( m_labelImbuing, "AnvilText")
			UI_MAP_ELEMENT( m_hiddenNameInput, "AnvilTextInput")
		UI_END_MAP_CHILD_ELEMENTS()

		UI_MAP_NAME(m_funcShowRedCross, L"ShowRedCross")
		UI_MAP_NAME(m_funcSetCostLabel, L"SetCostLabel")
	UI_END_MAP_ELEMENTS_AND_NAMES()

	virtual wstring getMoviePath();
	virtual void handleReload();

	virtual void tick();

	virtual int getSectionColumns(ESceneSection eSection);
	virtual int getSectionRows(ESceneSection eSection);
	virtual void GetPositionOfSection( ESceneSection eSection, UIVec2D* pPosition );
	virtual void GetItemScreenData( ESceneSection eSection, int iItemIndex, UIVec2D* pPosition, UIVec2D* pSize );
	virtual void handleSectionClick(ESceneSection eSection) {}
	virtual void setSectionSelectedSlot(ESceneSection eSection, int x, int y);

	virtual UIControl *getSection(ESceneSection eSection);

	void hideUnusedControls();
	void updateCostLabel();
	void setCostLabel(const wstring &label, bool canAfford);
	void showCross(bool show);
};
