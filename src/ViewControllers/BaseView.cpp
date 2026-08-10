#include "BaseView.h"

#include "Theme.h"
#include "ThemeWidgets.h"
#include "ViewController.h"

wxString BaseView::GetString(STRING_ID kStringId) const
{
	ViewController* const pController = Controller();
	if (NULL != pController)
	{
		return pController->Tr(kStringId);
	}
	return wxEmptyString;
}

BaseView::BaseView()
	: wxPanel(), m_pController(NULL), m_appView(AppView::None)
{
	m_pController = new ViewController(this);
}

BaseView::BaseView(wxWindow*      pParent,
                   AppView        appView,
                   wxWindowID     id,
                   const wxPoint& pos,
                   const wxSize&  size,
                   long           nStyle)
	: wxPanel(pParent, id, pos, size, nStyle),
	  m_pController(NULL),
	  m_appView(appView)
{
	m_pController = new ViewController(this);
}

BaseView::~BaseView()
{
	delete m_pController;
	m_pController = NULL;
}

void BaseView::Activate(const ViewArgs* /*pArgs*/)
{
	Show(true);
}

void BaseView::Deactivate()
{
	Show(false);
}

void BaseView::UpdateLabels()
{
}

void BaseView::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	const ColorRole kBgRole =
		(AppView::None == m_appView) ? ColorRole::PanelBg : ColorRole::WindowBg;

	SetBackgroundColour(theme.Get(kBgRole));
	SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(this, theme);
	Refresh(false);
}

void BaseView::BuildWidgets()
{
}

void BaseView::SetController(ViewController* pController)
{
	if (m_pController == pController)
	{
		return;
	}
	delete m_pController;
	m_pController = pController;
}

void BaseView::Dismiss()
{
	ViewController* const pController = Controller();
	if (NULL != pController)
	{
		pController->HandleDismiss();
	}
	else
	{
		/* No controller: just hide ourselves. */
		Deactivate();
	}
}

ViewController* BaseView::CreateViewController(IModelProvider* pModels)
{
	return new ViewController(this, pModels);
}

void BaseView::FinishInit(IModelProvider* pModels)
{
	WireController(pModels);
	BuildWidgets();
	ApplyTheme();
	UpdateLabels();
	if (NULL != Controller())
	{
		Controller()->Init();
	}
}

void BaseView::WireController(IModelProvider* pModels)
{
	SetController(CreateViewController(pModels));
}
