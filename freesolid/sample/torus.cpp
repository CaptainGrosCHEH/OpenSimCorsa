#include "SDL.h"
#include "SDL_opengl.h"

int main(int argc, char *argv[]);

int main(int argc, char *argv[])
{
  if(SDL_Init(SDL_INIT_VIDEO)<0) // try to initialize Video System
    {
      fprintf( stderr, "Video initialization failed: %s\n",SDL_GetError()); // if it failed, find out why
      return -1;
    }

  SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 5 ); // Set red frame buffer size
  SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 5 ); // Set green frame buffer size
  SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 5 ); // Set blue frame buffer size
  SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 ); // Set depth frame buffer size
  SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER,1); // Tell SDL we want Double buffering
  
  if(SDL_SetVideoMode(800,600,0,SDL_OPENGL|SDL_FULLSCREEN) == 0 )
    {
      fprintf(stderr, "Video mode set failed: %s\n",SDL_GetError()); // why did it failed?
      SDL_Quit(); // Release whatever SDL grabbed during SDL_Init
      return -1;
    }

  glViewport(0,0,800,600); // set the view port to take the whole screen
  glMatrixMode(GL_PROJECTION); // switch to the Projection Matrix
  glLoadIdentity(); // reset Projection Matrix
  gluPerspective(45.0f,800.0f/600.0f, 0.1f ,100.0f); // set our view to perspective
  glMatrixMode(GL_MODELVIEW); // switch to the Model View Matrix
  glLoadIdentity(); // reset Model View Matrix
  glClearColor(0.0f,0.0f,0.0f,0.0f); // Set our Clear Color to Black
  glShadeModel(GL_SMOOTH); // Enable Smooth Shading
  glClearDepth(1.0f); // Set the depth buffer
  glEnable(GL_DEPTH_TEST); // Enables Depth Testing
  glDepthFunc(GL_LEQUAL); // Type of depth test
  glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // Use really nice perspective calculations
  
  bool bRunning = true;
  SDL_Event event;
  while(bRunning)
    {
      if(SDL_PollEvent(&event))
	{
	  switch(event.type)
	    {
            case SDL_QUIT: // test to see if the user closed the app
	      bRunning = false;
	      break;
            case SDL_KEYDOWN: /* Handle a KEYDOWN event */
	      if(event.key.keysym.sym==SDLK_ESCAPE)
                bRunning = false; // quit if ESCAPE is pressed
	      break;
	    }
	}
      // here we would call our main rendering function
      // for now we just refresh the Window.
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear screen and depth buffer
      glLoadIdentity(); // reset current model view matrix
      SDL_GL_SwapBuffers(); // finally we swap our buffers
    } 
  return 0;
}
