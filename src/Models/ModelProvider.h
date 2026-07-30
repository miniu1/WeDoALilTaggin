#ifndef MODEL_PROVIDER_H
#define MODEL_PROVIDER_H

#include "IModelProvider.h"

#include "Ai/CAiManager.h"
#include "AiConfigModel.h"
#include "AiInterrogationModel.h"
#include "AiTrainingModel.h"
#include "CatalogModel.h"
#include "TagsModel.h"
#include "LibraryModel.h"
#include "LocalizationModel.h"
#include "SearchResultsModel.h"

/* ========================================================================= */
/* ============================== ModelProvider ============================ */
/* ========================================================================= */
/* Concrete mediator that owns one instance of each application model and
   hands out references through IModelProvider. Created once by TagginFrame
   and injected into the view/controller tree. */
/* ========================================================================= */
class ModelProvider : public IModelProvider
{
public:
	ModelProvider()
		: m_catalog(
			CAiManager::instance(),
			CAiManager::instance().Feedback()),
		  m_tags(
			CAiManager::instance(),
			CAiManager::instance()),
		  m_aiTraining(
			CAiManager::instance(),
			CAiManager::instance().Feedback(),
			CAiManager::instance().Config()),
		  m_aiInterrogation(
			CAiManager::instance(),
			CAiManager::instance().Feedback(),
			CAiManager::instance().Config(),
			CAiManager::instance(),
			m_tags),
		  m_aiConfig(CAiManager::instance().Config())
	{
	}

	ICatalogModel&         Catalog()         override { return m_catalog; }
	ILibraryModel&         Library()         override { return m_library; }
	ISearchResultsModel&   SearchResults()   override { return m_searchResults; }
	ITagsModel&            Tags()            override { return m_tags; }
	ILocalizationModel&    Localization()    override { return m_localization; }
	IAiInterrogationModel& AiInterrogation() override { return m_aiInterrogation; }
	IAiTrainingModel&      AiTraining()      override { return m_aiTraining; }
	IAiConfigModel&        AiConfig()        override { return m_aiConfig; }

private:
	CatalogModel       m_catalog;
	LibraryModel       m_library;
	SearchResultsModel m_searchResults;
	TagsModel          m_tags;
	LocalizationModel  m_localization;
	AiTrainingModel    m_aiTraining;
	AiInterrogationModel m_aiInterrogation;
	AiConfigModel      m_aiConfig;
};

#endif
