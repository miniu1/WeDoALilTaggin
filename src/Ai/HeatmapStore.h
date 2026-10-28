#ifndef AI_HEATMAP_STORE_H
#define AI_HEATMAP_STORE_H

#include "Ai/InterrogationTypes.h"

#include <map>
#include <string>

/* Persists CAM heatmaps keyed by filepath + tag name (SQLite). */
class CHeatmapStore
{
public:
	CHeatmapStore();
	explicit CHeatmapStore(const std::string& sDatabasePath);
	~CHeatmapStore();

	CHeatmapStore(const CHeatmapStore&) = delete;
	CHeatmapStore& operator=(const CHeatmapStore&) = delete;

	std::string DatabasePath() const;

	void StoreHeatmap(
		const std::string&     sFilepath,
		const std::string&     sTagName,
		const CSpatialHeatmap& rHeatmap);

	bool RemoveHeatmap(const std::string& sFilepath, const std::string& sTagName);

	/* Returns NULL when missing. Pointer valid until next mutating call. */
	const CSpatialHeatmap* GetHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) const;

	void ClearCache();

private:
	struct CHeatmapKey
	{
		std::string sFilepath;
		std::string sTagName;

		bool operator<(const CHeatmapKey& rOther) const
		{
			if (sFilepath != rOther.sFilepath)
			{
				return sFilepath < rOther.sFilepath;
			}
			return sTagName < rOther.sTagName;
		}
	};

	void EnsureSchema();
	bool LoadFromDb(const CHeatmapKey& rKey, CSpatialHeatmap& rOut) const;
	bool SaveToDb(const CHeatmapKey& rKey, const CSpatialHeatmap& rHeatmap) const;
	bool DeleteFromDb(const CHeatmapKey& rKey) const;

	std::string                         m_sDatabasePath;
	mutable std::map<CHeatmapKey, CSpatialHeatmap> m_Cache;
};

#endif
