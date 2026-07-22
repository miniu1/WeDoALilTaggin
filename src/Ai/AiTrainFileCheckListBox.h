#ifndef AI_TRAIN_FILE_CHECK_LIST_BOX_H
#define AI_TRAIN_FILE_CHECK_LIST_BOX_H

#include <vector>

#include <wx/checklst.h>

/* Check list that blocks checking unselectable rows unless override is on. */
class CAiTrainFileCheckListBox : public wxCheckListBox
{
public:
	CAiTrainFileCheckListBox(
		wxWindow*          pParent,
		wxWindowID         nId,
		const wxPoint&     Pos = wxDefaultPosition,
		const wxSize&      Size = wxDefaultSize,
		int                nStrings = 0,
		const wxString*    pChoices = NULL,
		long               nStyle = 0,
		const wxValidator& Validator = wxDefaultValidator,
		const wxString&    sName = wxListBoxNameStr)
		: wxCheckListBox(
			pParent,
			nId,
			Pos,
			Size,
			nStrings,
			pChoices,
			nStyle,
			Validator,
			sName),
		  m_bAllowUnsafeCheck(false),
		  m_nHoverItem(-1)
	{
		Bind(wxEVT_MOTION, &CAiTrainFileCheckListBox::OnMotion, this);
		Bind(wxEVT_LEAVE_WINDOW, &CAiTrainFileCheckListBox::OnLeaveWindow, this);
	}

	void SetItemSelectable(unsigned int unItem, bool bSelectable)
	{
		if (unItem >= m_itemSelectable.size())
		{
			m_itemSelectable.resize(unItem + 1, true);
		}
		m_itemSelectable[unItem] = bSelectable;
	}

	bool IsItemSelectable(unsigned int unItem) const
	{
		return unItem >= m_itemSelectable.size() || m_itemSelectable[unItem];
	}

	void SetAllowUnsafeCheck(bool bAllow)
	{
		m_bAllowUnsafeCheck = bAllow;
	}

	virtual void Check(unsigned int unItem, bool bCheck = true) wxOVERRIDE
	{
		if (bCheck && !m_bAllowUnsafeCheck && !IsItemSelectable(unItem))
		{
			wxCheckListBox::Check(unItem, false);
			return;
		}
		wxCheckListBox::Check(unItem, bCheck);
	}

private:
	void OnMotion(wxMouseEvent& rEvent)
	{
		const int nHit = HitTest(rEvent.GetPosition());
		if (nHit == m_nHoverItem)
		{
			rEvent.Skip();
			return;
		}

		m_nHoverItem = nHit;
		if (nHit >= 0 && static_cast<unsigned int>(nHit) < GetCount())
		{
			SetToolTip(GetString(static_cast<unsigned int>(nHit)));
		}
		else
		{
			UnsetToolTip();
		}
		rEvent.Skip();
	}

	void OnLeaveWindow(wxMouseEvent& rEvent)
	{
		m_nHoverItem = -1;
		UnsetToolTip();
		rEvent.Skip();
	}

	std::vector<bool> m_itemSelectable;
	bool              m_bAllowUnsafeCheck;
	int               m_nHoverItem;
};

#endif
