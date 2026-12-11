#include "mesh.h"

using namespace std;

#define POSITION_LOCATION   0
#define TEX_COORD_LOCATION 1
#define NORMAL_LOCATION     2

#define SAFE_DELETE(p) if (p) {delete p; p=NULL;}

Mesh::~Mesh()
{
  Clear();
}

void Mesh::Clear()
{
  for (unsigned int i = 0; i < textures.size(); i++){
    SAFE_DELETE(textures[i]);
  }

  if (buffers[0] != 0){
    glDeleteBuffers(sizeof(buffers)/sizeof(buffers[0]), buffers);
  }

  if (VAO != 0){
    glDeleteVertexArrays(1, &VAO);
    VAO = 0;
  }
}

bool Mesh::LoadMesh(const string& Filename)
{
  Clear();

  glGenVertexArrays(1, &VAO);
  glBindVertexArray(VAO);

  glGenBuffers(sizeof(buffers)/sizeof(buffers[0]), buffers);

  bool Ret = false;
  Assimp::Importer Importer;

  const aiScene* scene = Importer.ReadFile(Filename.c_str(), aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices);

  if (scene) {
    Ret = InitFromScene(scene, Filename);
  }
  else {
    printf("Erro ao analisar '%s': '%s'\n", Filename.c_str(), Importer.GetErrorString());
  }

  glBindVertexArray(0);

  return Ret;
}

bool Mesh::InitFromScene(const aiScene* scene, const string& Filename)
{
  meshes.resize(scene->mNumMeshes);
  textures.resize(scene->mNumMaterials);

  unsigned int NumVertices = 0;
  unsigned int NumIndices = 0;

  CountVerticesAndIndices(scene, NumVertices, NumIndices);

  ReserveSpace(NumVertices, NumIndices);

  InitAllMeshes(scene);

  if (!InitMaterials(scene, Filename)) {
    return false;
  }

  PopulateBuffers();

  return GLCheckError();
}

void Mesh::CountVerticesAndIndices(const aiScene* scene, unsigned int& NumVertices, unsigned int& NumIndices)
{
  for (unsigned int i = 0; i < meshes.size(); i++){
    meshes[i].MaterialIndex = scene->mMeshes[i]->mMaterialIndex;
    meshes[i].NumIndices = scene->mMeshes[i]->mNumFaces * 3;
    meshes[i].BaseVertex = NumVertices;
    meshes[i].BaseIndex = NumIndices;

    NumVertices += scene->meshes[i]->NumVertices;
    NumIndices += meshes[i].NumIndices;
  }
}

void Mesh::ReserveSpace(unsigned int NumVertices, unsigned int NumIndices)
{
  positions.reserve(NumVertices);
  normals.reserve(NumVertices);
  texCoords.reserve(NumVertices);
  indices.reserve(NumIndices);
}

void Mesh::InitAllMeshes(const aiScene* scene)
{
  for (unsigned int i=0; i< meshes.size(); i++){
    const aiMesh* ai_mesh = scene->mMeshes[i];
    InitSingleMesh(ai_mesh);
  }
}

void Mesh::InitSingleMesh(const aiMesh* ai_mesh)
{
  const aiVector3D Zero3D(0.0f, 0.0f, 0.0f);

  for (unsigned int i = 0; i < ai_mesh->mNumVertices; i++){
    const aiVector3D& pos = ai_mesh->mVertices[i];
    const aiVector3D& normal = ai_mesh->mNormals[i];
    const aiVector3D& texCoord = ai_mesh->HasTextureCoords(0) ? ai_mesh->mTextureCoords[0][i] : Zero3D;

    positions.push_back(Vector3f(pos.x, pos.y, pos.z));
    normals.push_back(Vector3f(normal.x, normal.y, normal.z));
    texCoords.push_back(Vector2f(texCoord.x, texCoord.y));
  }

  for (unsigned int i=0; i<ai_mesh->mNumFaces; i++){
    const aiFace* Face = ai_mesh->mFaces[i];
    assert(Face.mNUmIndices == 3);
    indices.push_back(Face.mIndices[0]);
    indices.push_back(Face.mIndices[1]);
    indices.push_back(Face.mIndices[2]);
  }
}

bool Mesh::InitMaterials(const aiScene* scene, const string& Filename)
{
  string::size_type SlashIndex = Filename.find_last_of("/");
  string Dir;

  if (SlashIndex == string::npos) {
    Dir = ".";
  }
  else if (SlashIndex == 0) {
    Dir = "/";
  }
  else {
    Dir = Filename.substr(0, SlashIndex);
  }

  bool Ret = true;

  for (unsigned int i=0; i<scene->mNumMaterials; i++){
    const aiMaterial* material = scene->mMaterials[i];

    textures[i] = NULL;

    if (material->GetTextureCount(aiTextureType_DIFFUSE) > 0){
      aiString Path;

      if (material->GetTexture(aiTextureType_DIFFUSE, 0, &Path, NULL, NULL, NULL, NULL, NULL) == AI_SUCCESS){
        string p(Path.data);

        if (p.substr(0, 2) == ".\\"){
          p = p.substr(2, p.size() - 2);
        }

        string FullPath = Dir + "/" + p;

        textures[i] = new Texture(GL_TEXTURE_2D, FullPath.c_str());

        if (!textures[i]->Load()) {
          printf("Erro ao carregar textura '%s'\n", FullPath.c_str());
          delete textures[i];
          textures[i] = NULL;
          Ret = false;
        }
        else {
          printf("Carregou a textura '%s'\n", FullPath.c_str());
        }
      }
    }
  }

  return Ret;
}

void Mesh::PopulateBuffers()
{
  glBindBuffer(GL_ARRAY_BUFFER, buffers[POS_VB]);
  glBufferData(GL_ARRAY_BUFFER, sizeof(positions[0]) * positions.size(), &positions[0], GL_STATIC_DRAW);
  glEnableVertexAttribArray(POSITION_LOCATION);
  glVertexAttribPointer(POSITION_LOCATION, 3, GL_FLOAT, GL_FALSE, 0, 0);

  glBindBuffer(GL_ARRAY_BUFFER, buffers[TEXCOORD_VB]);
  glBufferData(GL_ARRAY_BUFFER, sizeof(texCoords[0]) * texCoords.size(), &texCoords[0], GL_STATIC_DRAW);
  glEnableVertexAttribArray(TEX_COORD_LOCATION);
  glVertexAttribPointer(TEX_COORD_LOCATION, 2, GL_FLOAT, GL_FALSE, 0, 0);

  glBindBuffer(GL_ARRAY_BUFFER, buffers[NORMAL_VB]);
  glBufferData(GL_ARRAY_BUFFER, sizeof(normals[0]) * normals.size(), &normals[0], GL_STATIC_DRAW);
  glEnableVertexAttribArray(NORMAL_LOCATION);
  glVertexAttribPointer(NORMAL_LOCATION, 3, GL_FLOAT, GL_FALSE, 0, 0);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[INDEX_BUFFER]);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices[0]) * indices.size(), &indices[0], GL_STATIC_DRAW);
}

void Mesh::Render()
{
  glBindVertexArray(VAO);

  for (unsigned int i = 0; i < meshes.size(); i++){
    unsigned int materialIndex = meshes[i].MaterialIndex;

    assert(materialIndex < textures.size());

    if (textures[materialIndex]) {
      textures[materialIndex]->Bind(COLOR_TEXTURE_UNIT);
    }

    glDrawElementsBaseVertex(GL_TRIANGLES, meshes[i].NumIndices, GL_UNSIGNED_INT, (void*)(sizeof(unsigned int) * meshes[i].BaseIndex), meshes[i].BaseVertex);
  }

  glBindVertexArray(0);
}

void Mesh::Render(unsigned int NumIndices, const Matrix4f* WVPMats, const Matrix4f* WorldMats)
{

}
