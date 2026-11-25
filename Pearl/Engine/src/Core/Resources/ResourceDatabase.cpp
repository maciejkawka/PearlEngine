#include "Core/Common/pearl_pch.h"

#include "Core/Resources/ResourceDatabase.h"
#include "Core/Resources/IResourceDataLoader.h"
#include "Core/Utils/PathUtils.h"
#include "Core/Utils/StringUtils.h"

#include "Core/Events/EventManager.h"
#include "Core/Events/ResourceEvents.h"

#include <algorithm>

using namespace PrCore;

ResourceDatabase::~ResourceDatabase()
{
	RemoveAll();
	UnregisterAllLoaders();
}

ResourceDescPtr ResourceDatabase::Load(const std::string& p_path, std::shared_ptr<IResourceDataLoader> p_loader /*= nullptr*/)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	auto resourceDesc = ResourceByPath(lowerPath);
	if (resourceDesc == nullptr)
		resourceDesc = RegisterFileResourcePrivate(lowerPath);

	if (resourceDesc->state == ResourceState::Corrupted)
		PRLOG_WARN("Resource with ID {0} and path \"{1}\" is corrupted. Retrying to load.", resourceDesc->id, p_path);

	if (resourceDesc->state == ResourceState::Unloaded || resourceDesc->state == ResourceState::Registered || resourceDesc->state == ResourceState::Corrupted)
		LoadResourcePrivate(resourceDesc, p_loader);
	
	return resourceDesc;
}

ResourceDescPtr ResourceDatabase::Load(ResourceID p_id, std::shared_ptr<IResourceDataLoader> p_loader /*= nullptr*/)
{
	PR_ASSERT(p_id != InvalidID, "ResourceID is invalid.");

	auto resourceDesc = ResourceByID(p_id);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot load resource with ID {0}. ID does not exist.", p_id);
		return nullptr;
	}

	if (resourceDesc->origin != ResourceOrigin::File)
	{
		PRLOG_WARN("Cannot load resource with ID {0}. Only file resources can be loaded. Returning memory resource directly.", p_id);
		return resourceDesc;
	}

	if (resourceDesc->state == ResourceState::Corrupted)
		PRLOG_WARN("Resource with ID {0} and path \"{1}\" is corrupted. Retrying to load.", p_id, resourceDesc->filePath);

	if (resourceDesc->state == ResourceState::Unloaded || resourceDesc->state == ResourceState::Registered || resourceDesc->state == ResourceState::Corrupted)
		LoadResourcePrivate(resourceDesc, p_loader);
	
	return resourceDesc;
}

void ResourceDatabase::Unload(const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	auto resourceDesc = ResourceByPath(lowerPath);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot unload resource with path \"{0}\". Resource does not exist.", lowerPath);
		return;
	}

	if (resourceDesc->origin != ResourceOrigin::File)
	{
		PRLOG_WARN("Cannot unload resource with ID {0}, path \"{1}\". Only file resources can be loaded and unloaded. Use ResourceDatabase::Remove() to delete the memory resource.", resourceDesc->id, resourceDesc->filePath);
		return;
	}

	if (resourceDesc->state == ResourceState::Corrupted)
		PRLOG_WARN("Cannot unload resource with ID {0} path \"{1}\". Resource is corrupted.", resourceDesc->id, resourceDesc->filePath);

	if (resourceDesc->state == ResourceState::Loaded)
		UnloadResourcePrivate(resourceDesc);
}

void ResourceDatabase::Unload(ResourceID p_id)
{
	PR_ASSERT(p_id != InvalidID, "ResourceID is invalid.");

	auto resourceDesc = ResourceByID(p_id);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot unload resource with ID {0}. ID does not exist.", p_id);
		return;
	}

	if (resourceDesc->origin != ResourceOrigin::File)
	{
		PRLOG_WARN("Cannot unload resource with ID {0}. Only file resources can be loaded and unloaded, this is memory source. Use ResourceDatabase::Remove() to delete the memory resource.", p_id);
		return;
	}

	if (resourceDesc->state == ResourceState::Corrupted)
		PRLOG_WARN("Cannot unload resource with ID {0} path \"{1}\". Resource is corrupted.", p_id, resourceDesc->filePath);

	if (resourceDesc->state == ResourceState::Loaded)
		UnloadResourcePrivate(resourceDesc);
}

PrCore::ResourceDescPtr ResourceDatabase::Get(ResourceID p_id)
{
	PR_ASSERT(p_id != InvalidID, "ResourceID is invalid.");

	auto resourceDesc = ResourceByID(p_id);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot get resource with ID {0}. Resource is not registered.", p_id);
		return nullptr;
	}

	if (resourceDesc->origin == ResourceOrigin::File && (resourceDesc->state == ResourceState::Unloaded || resourceDesc->state == ResourceState::Registered))
	{
		if (LoadResourcePrivate(resourceDesc))
			FireCacheMiss(resourceDesc->id, resourceDesc->filePath);
	}

	return resourceDesc;
}

PrCore::ResourceDescPtr ResourceDatabase::Get(const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	auto resourceDesc = ResourceByPath(lowerPath);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot get resource with path \"{0}\". Resource is not registered.", lowerPath);
		return nullptr;
	}

	if (resourceDesc->origin == ResourceOrigin::File && (resourceDesc->state == ResourceState::Unloaded || resourceDesc->state == ResourceState::Registered))
	{
		if (LoadResourcePrivate(resourceDesc))
			FireCacheMiss(resourceDesc->id, resourceDesc->filePath);
	}

	return resourceDesc;
}

PrCore::ResourceDescPtr ResourceDatabase::Register(IResourceDataPtr p_resourceData)
{
	return RegisterMemoryResourcePrivate(p_resourceData);
}

PrCore::ResourceDescPtr ResourceDatabase::Register(const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	auto resourceDesc = ResourceByPath(lowerPath);
	if (resourceDesc)
	{
		PRLOG_WARN("Resource with path \"{0}\" already registered. Returning already registered", lowerPath);
		return resourceDesc;
	}

	return RegisterFileResourcePrivate(lowerPath);
}


bool ResourceDatabase::Remove(ResourceID p_id)
{
	PR_ASSERT(p_id != InvalidID, "ResourceID is invalid.");

	auto resourceDesc = ResourceByID(p_id);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot remove resource with ID {0}. Resource is not registered.", p_id);
		return false;
	}

	if (resourceDesc->origin == ResourceOrigin::File && resourceDesc->state == ResourceState::Loaded)
		UnloadResourcePrivate(resourceDesc);

	if (resourceDesc->origin == ResourceOrigin::Memory)
		m_memoryUsage -= resourceDesc->size;

	m_resourcesID.erase(resourceDesc->id);
	if(resourceDesc->origin == ResourceOrigin::File && !resourceDesc->filePath.empty())
		m_resourcesPaths.erase(resourceDesc->filePath);

	// Remove custom loader for the removed resource
	if(auto customLoaderIt = m_customLoaders.find(resourceDesc->id); customLoaderIt != m_customLoaders.end())
		m_customLoaders.erase(customLoaderIt);

	resourceDesc->id = InvalidID;
	resourceDesc->data = nullptr;
	resourceDesc->size = 0;
	resourceDesc->state = ResourceState::Unmanaged;

	return true;
}

PrCore::ResourceDescPtr ResourceDatabase::RegisterFileResourcePrivate(const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");

	auto resourceDesc = std::make_shared<ResourceDesc>();
	resourceDesc->id = Utils::UUIDGenerator().Generate();
	resourceDesc->filePath = p_path;
	resourceDesc->state = ResourceState::Registered;
	resourceDesc->origin = ResourceOrigin::File;
	resourceDesc->data = nullptr;
	resourceDesc->size = 0;

	m_resourcesID.emplace(resourceDesc->id, resourceDesc);
	m_resourcesPaths.emplace(resourceDesc->filePath, resourceDesc);

	return resourceDesc;
}

PrCore::ResourceDescPtr PrCore::ResourceDatabase::RegisterMemoryResourcePrivate(const IResourceDataPtr& p_resourceData)
{
	PR_ASSERT(p_resourceData, "Resource data is nullptr");

	auto resourceDesc = std::make_shared<ResourceDesc>();
	resourceDesc->id = Utils::UUIDGenerator().Generate();
	resourceDesc->filePath = "";
	resourceDesc->state = ResourceState::Registered;
	resourceDesc->origin = ResourceOrigin::Memory;
	resourceDesc->data = p_resourceData;
	resourceDesc->size = p_resourceData->GetByteSize();

	m_memoryUsage += resourceDesc->size;
	CheckMemoryBudget(resourceDesc);

	m_resourcesID.emplace(resourceDesc->id, resourceDesc);

	return resourceDesc;
}

bool PrCore::ResourceDatabase::LoadResourcePrivate(const ResourceDescPtr& p_resourceDesc, std::shared_ptr<IResourceDataLoader> p_loader /*= nullptr*/)
{
	PR_ASSERT(p_resourceDesc, "Resource is nullptr");
	PR_ASSERT(!p_resourceDesc->filePath.empty(), "Resource path is empty");

	const std::string& path = p_resourceDesc->filePath;
	IResourceDataPtr resourceData = nullptr;
	
	// Check if custom loader was passed to use
	if (p_loader)
	{
		resourceData = p_loader->LoadResource(path);
	}
	else
	{
		auto customLoader = m_customLoaders.find(p_resourceDesc->id);
		if (customLoader != m_customLoaders.end())
		{
			// Use a custom loader if assigned
			resourceData = customLoader->second->LoadResource(path);
		}
		else
		{
			// Use default loader for extension
			auto loaderIt = m_loaders.find(PathUtils::GetExtension(path));
			PR_ASSERT(loaderIt != m_loaders.end(), "Cannot load resource. Resource loader not registered.");

			if (loaderIt != m_loaders.end())
				resourceData = loaderIt->second->LoadResource(path);
		}
	}

	if (resourceData == nullptr)
	{
		PRLOG_WARN("Cannot load resource path \"{0}\" with ID {1}", path, p_resourceDesc->id);
		FireCorruptedEvent(p_resourceDesc->id, path);

		p_resourceDesc->data = nullptr;
		p_resourceDesc->size = 0;
		p_resourceDesc->state = ResourceState::Corrupted;
		p_resourceDesc->origin = ResourceOrigin::File;

		return false;
	}

	// Replace previously bound custom loader if another one was used
	if (p_loader)
		m_customLoaders.insert_or_assign(p_resourceDesc->id, p_loader);

	// Set resource data name for logging purpose
	resourceData->SetName(path);

	p_resourceDesc->data = resourceData;
	p_resourceDesc->size = resourceData->GetByteSize();
	p_resourceDesc->state = ResourceState::Loaded;
	p_resourceDesc->origin = ResourceOrigin::File;

	m_memoryUsage += p_resourceDesc->size;

	PRLOG_INFO("Loaded resource path \"{0}\" with UUID {1}", path, p_resourceDesc->id);
	FireLoadedEvent(p_resourceDesc->id, p_resourceDesc->filePath);

	CheckMemoryBudget(p_resourceDesc);

	return true;
}

PrCore::IResourceDataLoader* PrCore::ResourceDatabase::GetLoader(const std::string& p_fileExtension)
{
	PR_ASSERT(!p_fileExtension.empty(), "File extension is empty");
	auto lowerExt = PrCore::StringUtils::ToLower(p_fileExtension);

	auto it = m_loaders.find(lowerExt);
	if (it == m_loaders.end())
		return nullptr;

	// Return raw ptr, possible risk of deleting the ptr by the client.
	return it->second.get();
}

PrCore::ResourceDescPtr ResourceDatabase::SaveToFileAndLoad(ResourceID p_sourceId, const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "File path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	// Save to File
	bool success = SaveToFile(p_sourceId, lowerPath);

	if (!success)
	{
		PRLOG_WARN("Resource id {0} cannot be saved to file. Skipping loading.", p_sourceId);
		return nullptr;
	}

	auto customLoaderIt = m_customLoaders.find(p_sourceId);
	auto customLoader = customLoaderIt != m_customLoaders.end() ? customLoaderIt->second : nullptr;
	return Load(lowerPath, customLoader);
}

bool ResourceDatabase::SaveToFile(ResourceID p_sourceId, const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "File path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	// Get Load if necessary
	auto resourceDesc = Get(p_sourceId);
	if (resourceDesc == nullptr)
		return false;

	// Get loader
	bool success = false;
	auto customLoaderIt = m_customLoaders.find(resourceDesc->id);
	if (customLoaderIt != m_customLoaders.end())
	{
		success = customLoaderIt->second->SaveResourceOnDisc(resourceDesc->data, lowerPath);
	}
	else
	{
		auto loaderIt = m_loaders.find(PathUtils::GetExtension(lowerPath));
		PR_ASSERT(loaderIt != m_loaders.end(), "Cannot unload resource. Resource loader not registered.");

		if (loaderIt != m_loaders.end())
			success = loaderIt->second->SaveResourceOnDisc(resourceDesc->data, lowerPath);
	}
	
	return success;
}

void ResourceDatabase::ForEachResource(ResourceVisitor p_visitor)
{
	std::vector<ResourceDescPtr> resources;
	resources.reserve(m_resourcesID.size());
	for (auto& [_, resourceDesc] : m_resourcesID)
		resources.push_back(resourceDesc);

	for (auto& resourceDesc : resources)
		p_visitor(resourceDesc);
}

void ResourceDatabase::RemoveAll()
{
	std::vector<ResourceID> tempIDs;
	tempIDs.reserve(m_resourcesID.size());

	for (auto& [id, _] : m_resourcesID)
		tempIDs.push_back(id);
	
	for (auto id : tempIDs)
		Remove(id);
}

PrCore::ResourceDescPtr ResourceDatabase::GetMetadata(const std::string& p_path)
{
	PR_ASSERT(!p_path.empty(), "Resource path is empty");
	auto lowerPath = PrCore::StringUtils::ToLower(p_path);

	auto resourceDesc = ResourceByPath(lowerPath);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot get metadata of resource with path \"{0}\". Resource is not registered.", lowerPath);
		return nullptr;
	}

	return resourceDesc;
}

PrCore::ResourceDescPtr ResourceDatabase::GetMetadata(ResourceID p_id)
{
	PR_ASSERT(p_id != InvalidID, "ResourceID is invalid.");

	auto resourceDesc = ResourceByID(p_id);
	if (resourceDesc == nullptr)
	{
		PRLOG_WARN("Cannot get metadata of resource with ID {0}. Resource is not registered.", p_id);
		return nullptr;
	}

	return resourceDesc;
}

void ResourceDatabase::CheckMemoryBudget(ResourceDescPtr p_resource)
{
	// Budget 0 means unlimited
	if (m_memoryBudget != 0 && m_memoryUsage > m_memoryBudget)
		FireBudgetExceeded(p_resource->id, p_resource->filePath, m_memoryUsage, m_memoryBudget);
}

void ResourceDatabase::UnloadAll()
{
	std::vector<ResourceDescPtr> loadedResources;
	for (auto& [_, resourceDesc] : m_resourcesPaths)
	{
		if (resourceDesc->origin == ResourceOrigin::File && resourceDesc->state == ResourceState::Loaded)
			loadedResources.push_back(resourceDesc);
	}

	for (auto& resourceDesc : loadedResources)
	{
		if (resourceDesc->state == ResourceState::Loaded)
			UnloadResourcePrivate(resourceDesc);
	}
}

void ResourceDatabase::UnregisterLoader(const std::string& p_fileExtension)
{
	PR_ASSERT(!p_fileExtension.empty(), "File extension is empty");
	auto lowerExt = PrCore::StringUtils::ToLower(p_fileExtension);

	auto it = m_loaders.find(lowerExt);

	if (it == m_loaders.end())
	{
		PRLOG_WARN("Loader with extension \"{0}\" is not registered. Cannot unregister the loader.", lowerExt);
		return;
	}

	m_loaders.erase(it);
}

void ResourceDatabase::RegisterLoader(const std::string& p_fileExtension, std::unique_ptr<IResourceDataLoader> p_loader)
{
	PR_ASSERT(p_loader != nullptr, "Loader is nullptr");
	PR_ASSERT(!p_fileExtension.empty(), "File extension is empty");

	// Paths are lowercased on lookup, store the extension the same way
	auto lowerExt = PrCore::StringUtils::ToLower(p_fileExtension);

	if (m_loaders.find(lowerExt) != m_loaders.end())
		PRLOG_WARN("Loader with extension \"{0}\" already registered. Replacing the loader.", lowerExt);

	m_loaders.insert_or_assign(lowerExt, std::move(p_loader));
}

void ResourceDatabase::UnregisterAllLoaders()
{
	m_loaders.clear();
}

void PrCore::ResourceDatabase::UnloadResourcePrivate(const ResourceDescPtr& p_resourceDesc)
{
	PR_ASSERT(p_resourceDesc, "Resource is nullptr");
	PR_ASSERT(!p_resourceDesc->filePath.empty(), "Resource path is empty");

	const std::string& path = p_resourceDesc->filePath;
	auto customLoaderIt = m_customLoaders.find(p_resourceDesc->id);
	if (customLoaderIt != m_customLoaders.end())
	{
		// Check if resource was loaded with custom loader
		customLoaderIt->second->UnloadResource(p_resourceDesc->data);
	}
	else
	{
		// Use default loader for extension
		auto loaderIt = m_loaders.find(PathUtils::GetExtension(path));
		PR_ASSERT(loaderIt != m_loaders.end(), "Cannot unload resource. Resource loader not registered.");

		if (loaderIt != m_loaders.end())
			loaderIt->second->UnloadResource(p_resourceDesc->data);
	}

	m_memoryUsage -= p_resourceDesc->size;

	p_resourceDesc->data = nullptr;
	p_resourceDesc->size = 0;
	p_resourceDesc->state = ResourceState::Unloaded;

	PRLOG_INFO("Unloaded resource path \"{0}\" with UUID {1}", path, p_resourceDesc->id);
	FireUnloadedEvent(p_resourceDesc->id, path);
}

PrCore::ResourceDescPtr ResourceDatabase::ResourceByID(ResourceID p_id)
{
	auto find = m_resourcesID.find(p_id);

	if (find != m_resourcesID.end())
		return find->second;

	return nullptr;
}

PrCore::ResourceDescPtr ResourceDatabase::ResourceByPath(const std::string& p_path)
{
	auto find = m_resourcesPaths.find(p_path);

	if (find != m_resourcesPaths.end())
		return find->second;

	return nullptr;
}

void ResourceDatabase::FireBudgetExceeded(ResourceID p_id, const std::string& p_path, size_t p_usage, size_t p_budget)
{
	PrSystems::Get<EventManager>()->Fire<BudgetExceededEvent>(p_id, p_path, p_usage, p_budget);
}

void ResourceDatabase::FireCacheMiss(ResourceID p_id, const std::string& p_path)
{
	PrSystems::Get<EventManager>()->Fire<CacheMissEvent>(p_id, p_path);
}

void ResourceDatabase::FireCorruptedEvent(ResourceID p_id, const std::string& p_path)
{
	PrSystems::Get<EventManager>()->Fire<ResourceCorruptedEvent>(p_id, p_path);
}

void ResourceDatabase::FireLoadedEvent(ResourceID p_id, const std::string& p_path)
{
	PrSystems::Get<EventManager>()->Fire<ResourceLoadedEvent>(p_id, p_path);
}

void ResourceDatabase::FireUnloadedEvent(ResourceID p_id, const std::string& p_path)
{
	PrSystems::Get<EventManager>()->Fire<ResourceUnloadedEvent>(p_id, p_path);
}
