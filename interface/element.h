#ifndef ELEMENT_H
#define ELEMENT_H
#include <QString>

class iElement
{
public:
    virtual ~iElement() = default;

    virtual int getID() = 0;
    virtual QString getName() = 0;
};

#endif // ELEMENT_H
