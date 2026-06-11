#ifndef VIEW_FACTORY_H
#define VIEW_FACTORY_H

#include <cstddef> /* NULL */

#include "ViewManager.h" /* AppView */

/* Forward declarations - the factory only needs pointers here. */
class wxWindow;
class BaseView;
class IModelProvider;

/* ========================================================================= */
/* =============================== ViewFactory ============================= */
/* ========================================================================= */
/* Single place that knows how to construct each concrete view from its
   AppView id. Keeping the "which class for which id" switch here lets the
   rest of the app (ViewLayout / ViewManager) deal only in AppView + BaseView*
   and stay unaware of the concrete view types.

   The returned view is heap-allocated and parented to pParent; wxWidgets owns
   its lifetime via the parent, so callers hold non-owning pointers (and must
   not delete the result directly). Returns NULL for an unknown id. */
/* ========================================================================= */
class ViewFactory
{
public:
	static BaseView* Create(AppView view, wxWindow* pParent, IModelProvider* pModels);
};

#endif // VIEW_FACTORY_H
