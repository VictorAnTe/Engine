#pragma once

#include "Globals.h"

class Module
{
public:

	Module()
	{
	}

    virtual ~Module()
    {

    }

	virtual bool init() 
	{
		return true; 
	}

	virtual void update()
	{
	}

	virtual void resize(unsigned width, unsigned height)
	{
	}

    virtual void preRender()
    {
    }

    virtual void postRender()
	{
	}

    virtual void render()
    {
    }

    virtual bool cleanUp()
	{ 
		return true; 
	}
};
