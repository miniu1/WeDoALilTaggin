#ifndef I_AI_MODEL_BACKEND_H
#define I_AI_MODEL_BACKEND_H

#include "Ai/IAiModelInterrogationBackend.h"
#include "Ai/IAiModelTrainingBackend.h"
#include "Ai/IAiModelVocabularyBackend.h"
#include "Ai/InterrogationTypes.h"
#include "Media/MediaFileType.h"

#include <string>

/* ========================================================================= */
/* ============================ IAiModelBackend ============================ */
/* ========================================================================= */
/* Plugin identity for one concrete AI model under CAiManager.
   Capability getters may return null when unsupported. Those getters are for
   CAiManager and its private services only - never expose them through public
   engine / UI mediator APIs. */
/* ========================================================================= */
class IAiModelBackend
{
public:
	virtual ~IAiModelBackend() {}

	virtual std::string    Id() const = 0;
	virtual EAiBackendRole Role() const = 0;

	/* Media kinds this model can interrogate / train on. CAiManager (via
	   AiMediaSupport) keeps every other file away from the model. */
	virtual bool SupportsMediaKind(EMediaKind eKind) const = 0;

	/* Null when this model does not interrogate. */
	virtual IAiModelInterrogationBackend* Interrogation() = 0;
	virtual const IAiModelInterrogationBackend* Interrogation() const = 0;

	/* Null when this model does not train. */
	virtual IAiModelTrainingBackend* Training() = 0;
	virtual const IAiModelTrainingBackend* Training() const = 0;

	/* Null when this model has no autocomplete vocabulary. */
	virtual IAiModelVocabularyBackend* Vocabulary() = 0;
	virtual const IAiModelVocabularyBackend* Vocabulary() const = 0;
};

#endif
