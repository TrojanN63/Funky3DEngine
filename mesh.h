#ifndef MESH_H
#define MESH_H

#include <map>
#include <vector>
#include <GL/glew.h>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "math.h"
#include "texture.h"
#include "transform.h"

using namespace std;

class Mesh
{
  public:
    Mesh() {};
    ~Mesh();

    bool LoadMesh(const std::string& Filename);

    void Render();

    void Render(unsigned int NumInstances, const Matrix4f* WVPMats, const Matrix4f* WorldMats);

    Transform& GetWorldTransform() {return world_transform;}

  private:
    void Clear();

    bool InitFromScene(const aiScene* scene, const std::string& Filename);

    void CountVerticesAndIndices(const aiScene* scene, unsigned int& NumVertices, unsigned int& NumIndices);

    void ReserveSpace(unsigned int NumVertices, unsigned int NumIndices);

    void InitAllMeshes(const aiScene* scene);

    void InitSingleMesh(const aiMesh* ai_mesh);

    bool InitMaterials(const aiScene* scene, const std::string& Filename);

    void PopulateBuffers();

#define INVALID_MATERIAL 0xFFFFFFFF

    enum BUFFER_TYPE {
      INDEX_BUFFER = 0,
      POS_VB       = 1,
      TEXCOORD_VB  = 2,
      NORMAL_VB    = 3,
      WVP_MAT_VB   = 4,
      WORLD_MAT_VB = 5,
      NUM_BUFFERS  = 6
    };

    Transform world_transform;
    GLuint VAO = 0;
    GLuint buffers[NUM_BUFFERS] = { 0 };

    struct MeshEntry {
      MeshEntry()
      {
        NumIndices = 0;
        BaseVertex = 0;
        BaseIndex = 0;
        MaterialIndex = INVALID_MATERIAL;
      }

      unsigned int NumIndices;
      unsigned int BaseVertex;
      unsigned int BaseIndex;
      unsigned int MaterialIndex;
    };

    std::vector<MeshEntry> meshes;
    std::vector<Texture*> textures;

    vector<Vector3f> positions;
    vector<Vector3f> normals;
    vector<Vector2f> texCoords;
    vector<unsigned int> indices;
};

#endif /* MESH_H */
