#include "SideBarView.h"

#include "SideBarViewController.h"
#include "Theme.h"
#include "ThemeWidgets.h"
#include "UiLayout.h"

#include <wx/button.h>
#include <wx/dcclient.h>
#include <wx/sizer.h>

SideBarView::SideBarView(wxWindow* pParent, const std::vector<NavLink>& rNavLinks)
	: Base(pParent, AppView::None),
	  m_NavLinks(rNavLinks),
	  m_ViewNavLinks(),
	  m_DefaultNavLabels()
{
}

void SideBarView::BuildWidgets()
{
	/* Concrete controller is already installed (FinishInit wires it first). */
	const int nFixedWidth = ComputeFixedSideBarWidthPx();
	SetMinSize(wxSize(nFixedWidth, -1));
	SetMaxSize(wxSize(nFixedWidth, -1));

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);

	m_ViewNavLinks.clear();
	m_ViewNavLinks.reserve(m_NavLinks.size());

	for (size_t i = 0; i < m_NavLinks.size(); ++i)
	{
		std::unique_ptr<ViewNavLink> pLink(
			new ViewNavLink(this, m_NavLinks[i]));
		ViewNavLink* const pRawLink = pLink.get();
		pRawLink->SetOnClickCb(
			[this](const ViewNavLink& rClicked) {
				OnViewNavLinkClick(rClicked);
			});

		wxButton* const pButton = pRawLink->GetButton();
		if (NULL != pButton)
		{
			pSizer->Add(
				pButton,
				0,
				wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
				UI_FORM_MARGIN_PX);
		}

		m_ViewNavLinks.push_back(std::move(pLink));
	}

	pSizer->AddSpacer(UI_FORM_MARGIN_PX);
	SetSizer(pSizer);
}

void SideBarView::EnsureDefaultNavLabels()
{
	if (!m_DefaultNavLabels.empty())
	{
		return;
	}

	ViewController* const pController = Controller();
	if (NULL == pController)
	{
		return;
	}

	m_DefaultNavLabels.reserve(m_NavLinks.size());
	for (size_t i = 0; i < m_NavLinks.size(); ++i)
	{
		m_DefaultNavLabels.push_back(
			pController->TrDefault(m_NavLinks[i].m_eStringId));
	}
}

int SideBarView::ComputeFixedSideBarWidthPx()
{
	int nWidth = 0;

	EnsureDefaultNavLabels();
	if (m_DefaultNavLabels.empty())
	{
	}
	else
	{
		wxClientDC Dc(this);
		Dc.SetFont(ViewNavLink::MakeNavLabelFont());

		int nMaxLabelWidth = 0;
		for (size_t i = 0; i < m_DefaultNavLabels.size(); ++i)
		{
			const int nLabelWidth =
				Dc.GetTextExtent(m_DefaultNavLabels[i]).GetWidth();
			if (nLabelWidth > nMaxLabelWidth)
			{
				nMaxLabelWidth = nLabelWidth;
			}
		}

		const int nSidePadWidth = Dc.GetTextExtent(
			wxString(wxT('M'), UI_SIDEBAR_LABEL_PAD_CHARS)).GetWidth();

		nWidth =
			nMaxLabelWidth
			+ (2 * UI_FORM_MARGIN_PX)
			+ (2 * nSidePadWidth);
	}

	return nWidth;
}

void SideBarView::UpdateLabels()
{
	for (size_t i = 0; i < m_ViewNavLinks.size(); ++i)
	{
		ViewNavLink* const pLink = m_ViewNavLinks[i].get();
		if (NULL == pLink)
		{
		}
		else
		{
			pLink->UpdateButtonLabel(GetString(pLink->GetStringId()));
		}
	}
}

void SideBarView::ApplyTheme()
{
	BaseView::ApplyTheme();

	const Theme& theme = Theme::instance();
	const wxColour ButtonBg = theme.Get(ColorRole::ControlBg);

	for (size_t i = 0; i < m_ViewNavLinks.size(); ++i)
	{
		ViewNavLink* const pLink = m_ViewNavLinks[i].get();
		if (NULL == pLink)
		{
			continue;
		}

		wxButton* const pButton = pLink->GetButton();
		if (NULL != pButton)
		{
			ThemeWidgets::ApplyToWidget(pButton, theme);
		}
		pLink->UpdateButtonTheme(ButtonBg);
		pLink->ApplyNavLabelFont();
	}
}

ViewController* SideBarView::CreateViewController(IModelProvider* pModels)
{
	return new SideBarViewController(this, pModels);
}

void SideBarView::OnViewNavLinkClick(const ViewNavLink& rViewLink)
{
	SideBarViewController* const pController = GetController();
	if (NULL == pController)
	{
	}
	else
	{
		pController->HandleViewNavLinkClick(rViewLink);
	}
}
