#include <stdio.h>
#include <string.h>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <vector>
#include <fstream>
#include <cmath>
#include "transform.h"
#include "camera.h"
#include "projection.h"
#include "texture.h"
#include "mesh.h"

using namespace std;

const char* pVSFileName = "../shader.vs";
const char* pFSFileName = "../shader.fs";

int width = 1920;
int height = 1200;

Vector3f CameraPos(0.0f, 1.0f, 0.0f);
Vector3f CameraTarget(0.0f, 0.0f, 1.0f);
Vector3f CameraUp(0.0f, 1.0f, 0.0f);
Camera Player(width, height, CameraPos, CameraTarget, CameraUp);
Projection Proj(width, height);

struct Vertex {
  Vector3f pos;
  Vector2f tex;

  Vertex() {}

  Vertex(const Vector3f& pos_, const Vector2f& tex_)
  {
    pos = pos_;
    tex = tex_;
  }
};

class Bucket
{
  public:
    Bucket();
    ~Bucket();

    bool Init();
    void Scene();
    void KeyboardDown(unsigned char key, int mouse_x, int mouse_y);
    void KeyboardUp(unsigned char key, int mouse_x, int mouse_y);
    void SpecialKeyboardUp(int key, int mouse_x, int mouse_y);
    void SpecialKeyboardDown(int key, int mouse_x, int mouse_y);
    void PassiveMouse(int x, int y);

  private:
    void CompileShaders();
    void AddShader(GLuint ShaderProgram, const char* pShaderText, GLenum ShaderType);

    GLuint WVPLocation;
    GLuint SamplerLocation;

    Texture* texture = NULL;

    Mesh* mesh = NULL;
};

Bucket::Bucket()
{
  GLclampf Red = 0.1f, Green = 0.1f, Blue = 0.1f, Alpha = 1.0f;
  glClearColor(Red, Green, Blue, Alpha);

  glEnable(GL_CULL_FACE);
  glFrontFace(GL_CW);
  glCullFace(GL_BACK);

}

Bucket::~Bucket()
{
  if (texture){
    delete texture;
  }
}

bool Bucket::Init()
{
  CompileShaders();

  texture = new Texture(GL_TEXTURE_2D, "../Modelos/textures/metal.jpg");

  if (!texture -> Load()){
    return false;
  }

  texture -> Bind(GL_TEXTURE0);
  glUniform1i(SamplerLocation, 0);

  mesh = new Mesh();
  if (!mesh->LoadMesh("../Modelos/daes/bucket.dae")){
    return false;
  }

  return true;
}

void Bucket::Scene()
{
  glClear(GL_COLOR_BUFFER_BIT);
  
  Transform& worldTransform = mesh->GetWorldTransform();

  worldTransform.Scale(0.01f, 0.01f, 0.01f);
  worldTransform.Position(0.0f, 0.0f, 2.0f);
  //worldTransform.Rotate(0.0f, 0.0f, 0.0f);
  
  Matrix4f World = worldTransform.Matrix();

  Matrix4f CameraTransform = Player.Matrix();
  Player.Move();

  Matrix4f Screen = Proj.Matrix();

  Matrix4f WVP = Screen * CameraTransform * World;
  glUniformMatrix4fv(WVPLocation, 1, GL_TRUE, &WVP.m[0][0]);

  mesh->Render();

  glutPostRedisplay();
  glutSwapBuffers();
}

bool ReadFile(const char* pFIleName, string& outFile)
{
  ifstream f(pFIleName);

  bool ret = false;

  if (f.is_open()) {
    string line;
    while (getline(f, line)) {
      outFile.append(line);
      outFile.append("\n");
    }
    f.close();
    ret = true;
  }else{
    fprintf(stderr, "Erro na leitura de arquivo de shader\n");
    exit(1);
  }

  return ret;
}

void Bucket::AddShader(GLuint ShaderProgram, const char* pShaderText, GLenum ShaderType)
{
  GLuint ShaderObj = glCreateShader(ShaderType);

  if (ShaderObj==0){
    fprintf(stderr, "Erro criando tipo do shader %d\n", ShaderType);
    exit(0);
  }

  const GLchar* p[1];
  p[0] = pShaderText;

  GLint Lengths[1];
  Lengths[0] = (GLint)strlen(pShaderText);

  glShaderSource(ShaderObj, 1, p, Lengths);
  glCompileShader(ShaderObj);

  GLint success;
  glGetShaderiv(ShaderObj, GL_COMPILE_STATUS, &success);

  if (!success){
    GLchar InfoLog[1024];
    glGetShaderInfoLog(ShaderObj, 1024, NULL, InfoLog);
    fprintf(stderr, "Erro ao compilar tipo de shader %d: '%s'\n", ShaderType, InfoLog);
    exit(1);
  }

  glAttachShader(ShaderProgram, ShaderObj);
}

void Bucket::CompileShaders()
{
  GLuint ShaderProgram = glCreateProgram();

  if (ShaderProgram == 0){
    fprintf(stderr, "Erro ao criar programa do shader\n");
    exit(1);
  }

  string vertS, fragS;

  if (!ReadFile(pVSFileName, vertS)) {
    exit(1);
  }

  AddShader(ShaderProgram, vertS.c_str(), GL_VERTEX_SHADER);
  
  if (!ReadFile(pFSFileName, fragS)) {
    exit(1);
  }

  AddShader(ShaderProgram, fragS.c_str(), GL_FRAGMENT_SHADER);

  GLint Success = 0;
  GLchar ErrorLog[1024] = { 0 };

  glLinkProgram(ShaderProgram);

  glGetProgramiv(ShaderProgram, GL_LINK_STATUS, &Success);

  if (Success == 0){
    glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
    fprintf(stderr, "Erro linkando programa do shader: '%s'\n", ErrorLog);
  }

  glValidateProgram(ShaderProgram);
  glGetProgramiv(ShaderProgram, GL_VALIDATE_STATUS, &Success);
  if (!Success){
    glGetProgramInfoLog(ShaderProgram, sizeof(ErrorLog), NULL, ErrorLog);
    fprintf(stderr, "Programa de shader inválido: '%s'\n", ErrorLog);
    exit(1);
  }

  glUseProgram(ShaderProgram);
}

Bucket* TheBucket = NULL;

void RenderScene()
{
  TheBucket->Scene();
}

static void KeyboardDown(unsigned char key, int mouse_x, int mouse_y)
{
  Player.KeyDown(key);
}
static void SpecialKeyboardDown(int key, int mouse_x, int mouse_y)
{
  Player.KeyDown(key);
}

static void KeyboardUp(unsigned char key, int mouse_x, int mouse_y)
{
  Player.KeyUp(key);
}
static void SpecialKeyboardUp(int key, int mouse_x, int mouse_y)
{
  Player.KeyUp(key);
}

static void PassiveMouse(int x, int y)
{
  Player.Mouse(x, y);
}

static void InitializeGlutCallbacks()
{
  glutDisplayFunc(RenderScene);

  glutKeyboardFunc(KeyboardDown);
  glutKeyboardUpFunc(KeyboardUp);

  glutSpecialFunc(SpecialKeyboardDown);
  glutSpecialUpFunc(SpecialKeyboardUp);

  glutPassiveMotionFunc(PassiveMouse);
}

int main(int argc, char** argv)
{
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH);

  glutInitWindowSize(width, height);

  int x = 1000;
  int y = 600;
  glutInitWindowPosition(x, y);
  int win = glutCreateWindow("Test");

  InitializeGlutCallbacks();
  glutIgnoreKeyRepeat(1);
  glutSetCursor(GLUT_CURSOR_NONE);
  glutWarpPointer(width / 2, height / 2);

  GLenum res = glewInit();
  if (res != GLEW_OK){
    fprintf(stderr, "ERROR: '%s'\n", glewGetErrorString(res));
    return -1;
  }

  TheBucket = new Bucket();
  if (!TheBucket -> Init()){
    return 1;
  }

  glutMainLoop();

  return 0;
}
