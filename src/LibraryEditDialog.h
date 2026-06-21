#ifndef LIBRARY_EDIT_DIALOG_H
#define LIBRARY_EDIT_DIALOG_H

#include "BaseForm.h"

#include "Localization.h"

class IModelProvider;
class wxStaticText;
class wxTextCtrl;

/* ========================================================================= */
/* ============================ LibraryEditDialog ========================== */
/* ========================================================================= */
/* Modal "edit" panel shown from the Library when the user asks to modify an
   item. It presents the item's current name (editable) and a details view
   (the item's JSON, editable) so the modify surface is visible, plus a clear
   note that saving is not yet wired. The dialog performs NO persistence: the
   caller treats wxID_OK purely as an acknowledged stub. Kept uniform across
   all item kinds so a single dialog covers tags / attributes / entities /
   files until per-kind editing is implemented. */
/* ========================================================================= */
class LibraryEditDialog : public BaseForm
{
public:
	LibraryEditDialog(wxWindow*       pParent,
	                  IModelProvider* pModels,
	                  const wxString& sKind,
	                  const wxString& sName,
	                  const wxString& sDetails);
	~LibraryEditDialog();

	/* Convenience accessors for the (currently unused) edited values, so a
	   future implementation can read what the user typed. */
	wxString GetEditedName()    const;
	wxString GetEditedDetails() const;

private:
	void UpdateLabels();

	wxString           m_sKind;
	wxStaticText*      m_pNameLabel;
	wxStaticText*      m_pDetailsLabel;
	wxStaticText*      m_pNoteLabel;
	wxTextCtrl*        m_pNameInput;
	wxTextCtrl*        m_pDetailsInput;
	LanguageListenerId m_languageListenerId;
};

#endif
