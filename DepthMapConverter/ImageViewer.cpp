#include "ImageViewer.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <iostream>
#include <utility>
#include <exception>

namespace
{
    const Mesh* currentMesh=nullptr;
    Config settings;
    Image currentImage;
    int windowWidth=1000,windowHeight=800;

    void updateTitle()
    {
        const std::string title="Lab 4 - "+settings.reflection.type+" | 1 Lambert  2 Phong  3 Oren-Nayar  Esc Exit";
        glutSetWindowTitle(title.c_str());
    }
    void displayImage()
    {
        glClearColor(0.098f,0.114f,0.141f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        const float factor=std::min(float(windowWidth)/currentImage.width,float(windowHeight)/currentImage.height);
        const float drawWidth=currentImage.width*factor, drawHeight=currentImage.height*factor;
        glRasterPos2f(-drawWidth/windowWidth,-drawHeight/windowHeight);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glPixelZoom(factor,factor);
        glDrawPixels(currentImage.width,currentImage.height,GL_RGB,GL_UNSIGNED_BYTE,currentImage.rgb.data());
        glPixelZoom(1,1);
        glutSwapBuffers();
    }
    void resizeImage(int w,int h)
    {
        windowWidth=std::max(1,w); windowHeight=std::max(1,h);
        glViewport(0,0,windowWidth,windowHeight);
        glutPostRedisplay();
    }
    void imageKeyboard(unsigned char key,int,int)
    {
        if(key==27) {glutLeaveMainLoop(); return;}
        std::string type;
        if(key=='1') type="lambert";
        else if(key=='2') type="phong";
        else if(key=='3') type="oren_nayar";
        else return;
        if(type==settings.reflection.type) return;
        try
        {
            Config next=settings;
            next.reflection.type=type;
            Image img=renderImage(*currentMesh,next);
            settings=std::move(next);
            currentImage=std::move(img);
            printImageInfo(settings,currentImage);
            updateTitle();
            glutPostRedisplay();
        }
        catch(const std::exception& e) {std::cerr<<e.what()<<'\n';}
    }
}

void runImageViewer(int argc,char** argv,const Mesh& mesh,Config config,Image image)
{
    currentMesh=&mesh;
    settings=std::move(config);
    currentImage=std::move(image);
    windowWidth=std::min(settings.width,1200); windowHeight=std::min(settings.height,900);
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(windowWidth,windowHeight);
    glutCreateWindow("Lab 4 - software rendering");
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE,GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    updateTitle();
    glutDisplayFunc(displayImage);
    glutReshapeFunc(resizeImage);
    glutKeyboardFunc(imageKeyboard);
    glutMainLoop();
}
