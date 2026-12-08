#include "../include/Chunk.h"

void InsertVerteciesToMesh(std::vector<unsigned int> &indices, std::vector<float> &mesh, const Vertex verticies[], size_t verticiesSize, glm::vec3 offset);

Chunk::Chunk(glm::vec3 _pos)
{
	this->pos = _pos;
	this->chunkPos = glm::vec3(std::floor(this->pos.x / CHUNK_SIZE),
							   std::floor(this->pos.y / CHUNK_SIZE),
							   std::floor(this->pos.z / CHUNK_SIZE));
	this->VAO = 0;
	this->VBO = 0;
	this->EBO = 0;
	this->isReady = false;
}

Chunk::~Chunk()
{
	// delete active mesh
	glDeleteVertexArrays(1, &(this->VAO)); this->VAO = 0;
	glDeleteBuffers(1, &(this->VBO)); this->VBO = 0;
	glDeleteBuffers(1, &(this->EBO)); this->EBO = 0;
	this->mesh.clear();
}

void Chunk::GenVoxels()
{
	for(int y = 0; y < CHUNK_SIZE; y++)
	{
		for(int z = 0; z < CHUNK_SIZE; z++)
		{
			for(int x = 0; x < CHUNK_SIZE; x++)
			{
				if (y + this->pos.y + (this->pos.z + this->pos.x) / CHUNK_SIZE <= 0)
					this->voxels[y][z][x] = GRASSBLOCK;
				else
					this->voxels[y][z][x] = EMPTYBLOCK;
			}
		}
	}
}

void Chunk::GenMesh(const std::list<Chunk*>& chunks)
{
	// if no mesh loaded then load new mesh
	if (this->VAO != 0 || this->mesh.size() != 0)
		return ;

	Chunk* topChunkNeighbour = NULL; Chunk* bottomChunkNeighbour = NULL;
	Chunk* leftChunkNeighbour = NULL; Chunk* rightChunkNeighbour = NULL;
	Chunk* frontChunkNeighbour = NULL; Chunk* backChunkNeighbour = NULL;

	// find adjacent chunks (maybe use unoredered_map for chunk storage)
	for (auto& chunk : chunks)
	{
		if (chunk->pos == glm::vec3(this->pos.x, this->pos.y + CHUNK_SIZE, this->pos.z))
			topChunkNeighbour = chunk;
		if (chunk->pos == glm::vec3(this->pos.x, this->pos.y - CHUNK_SIZE, this->pos.z))
			bottomChunkNeighbour = chunk;
		if (chunk->pos == glm::vec3(this->pos.x - CHUNK_SIZE, this->pos.y, this->pos.z))
			leftChunkNeighbour = chunk;
		if (chunk->pos == glm::vec3(this->pos.x + CHUNK_SIZE, this->pos.y, this->pos.z))
			rightChunkNeighbour = chunk;
		if (chunk->pos == glm::vec3(this->pos.x, this->pos.y, this->pos.z + CHUNK_SIZE))
			frontChunkNeighbour = chunk;
		if (chunk->pos == glm::vec3(this->pos.x, this->pos.y, this->pos.z - CHUNK_SIZE))
			backChunkNeighbour = chunk;
	}

	// Reserve worst-case capacity: every voxel shows all 6 faces
	size_t maxVoxels = static_cast<size_t>(CHUNK_SIZE) * CHUNK_SIZE * CHUNK_SIZE;
	size_t maxFaces = maxVoxels * 6;
	this->mesh.reserve(maxFaces * VERTICIES_IN_FACE_RAW * ITEMS_IN_VERTEX);
	this->indices.reserve(maxFaces * VERTICIES_IN_FACE_DRAWN);

	for (int y = 0; y < CHUNK_SIZE; y++)
	{
		for (int z = 0; z < CHUNK_SIZE; z++)
		{
			for (int x = 0; x < CHUNK_SIZE; x++)
			{
				if (this->voxels[y][z][x] == EMPTYBLOCK)
					continue;
					
				if (y == 0 && bottomChunkNeighbour != NULL && bottomChunkNeighbour->voxels[CHUNK_SIZE - 1][z][x] == EMPTYBLOCK ||
					y != 0 && this->voxels[y-1][z][x] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceBottom, sizeof(verticiesFaceBottom) / sizeof(verticiesFaceBottom[0]), glm::vec3(x, y, z));
				
				if (y == CHUNK_SIZE - 1 && topChunkNeighbour != NULL && topChunkNeighbour->voxels[0][z][x] == EMPTYBLOCK ||
				y != CHUNK_SIZE - 1 && this->voxels[y+1][z][x] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceTop, sizeof(verticiesFaceTop) / sizeof(verticiesFaceTop[0]), glm::vec3(x, y, z));
				
				if (z == 0 && backChunkNeighbour != NULL && backChunkNeighbour->voxels[y][CHUNK_SIZE - 1][x] == EMPTYBLOCK ||
				z != 0 && this->voxels[y][z-1][x] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceBack, sizeof(verticiesFaceBack) / sizeof(verticiesFaceBack[0]), glm::vec3(x, y, z));
				
				if (z == CHUNK_SIZE - 1 && frontChunkNeighbour != NULL && frontChunkNeighbour->voxels[y][0][x] == EMPTYBLOCK ||
				z != CHUNK_SIZE - 1 && this->voxels[y][z+1][x] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceFront, sizeof(verticiesFaceFront) / sizeof(verticiesFaceFront[0]), glm::vec3(x, y, z));
				
				if (x == 0 && leftChunkNeighbour != NULL && leftChunkNeighbour->voxels[y][z][CHUNK_SIZE - 1] == EMPTYBLOCK ||
				x != 0 && this->voxels[y][z][x-1] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceLeft, sizeof(verticiesFaceLeft) / sizeof(verticiesFaceLeft[0]), glm::vec3(x, y, z));
				
				if (x == CHUNK_SIZE - 1 && rightChunkNeighbour != NULL && rightChunkNeighbour->voxels[y][z][0] == EMPTYBLOCK ||
				x != CHUNK_SIZE - 1 && this->voxels[y][z][x+1] == EMPTYBLOCK)
					InsertVerteciesToMesh(this->indices, this->mesh, verticiesFaceRight, sizeof(verticiesFaceRight) / sizeof(verticiesFaceRight[0]), glm::vec3(x, y, z));
			}
		}
	}
}

void Chunk::GenBuffers()
{
	glGenVertexArrays(1, &(this->VAO));
	glGenBuffers(1, &(this->VBO));
	glGenBuffers(1, &(this->EBO));

	glBindVertexArray(this->VAO);

	glBindBuffer(GL_ARRAY_BUFFER, this->VBO);
	glBufferData(GL_ARRAY_BUFFER, this->mesh.size() * sizeof(this->mesh[0]), this->mesh.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(this->indices[0]), this->indices.data(), GL_STATIC_DRAW);

	// setting position attribute
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	// setting texture coordinate attribute
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	this->isReady = true;
}

void InsertVerteciesToMesh(std::vector<unsigned int> &indices, std::vector<float> &mesh, const Vertex verticies[], size_t verticiesSize, glm::vec3 offset)
{
	size_t baseVertex = mesh.size() / ITEMS_IN_VERTEX;

	for (size_t i = 0; i < verticiesSize; i++)
	{
		mesh.push_back(verticies[i].pos.x + offset.x);
		mesh.push_back(verticies[i].pos.y + offset.y);
		mesh.push_back(verticies[i].pos.z + offset.z);
		mesh.push_back(verticies[i].tex.x);
		mesh.push_back(verticies[i].tex.y);
	}
	// gen indices
	for (int j = 0; j < VERTICIES_IN_FACE_DRAWN; j++)
		indices.push_back(indicesFace[j] + static_cast<unsigned int>(baseVertex));
}
