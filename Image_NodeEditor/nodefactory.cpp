#include"nodefactory.h"
#include"imageread.h"
#include"imagederive.h"
#include"show_image.h"
#include"zoom.h"
#include"spin.h"
#include"tailor.h"
#include"slur.h"
#include"sharpen.h"
#include"bright.h"
#include"hue.h"
#include"mask.h"
#include"morphology.h"
#include"gray.h"
#include"edge.h"
#include"opposition.h"
#include"autosize.h"

node* node_factory::create_node(std::string node_type) {
	if (node_type == "imageread")      return new imageread();
	if (node_type == "imagederive")    return new imagederive();
	if (node_type == "show_image")     return new show_image();
	if (node_type == "zoom")           return new zoom();
	if (node_type == "spin")           return new spin();
	if (node_type == "tailor")         return new tailor();
	if (node_type == "slur")           return new slur();
	if (node_type == "sharpen")        return new sharpen();
	if (node_type == "bright")         return new bright();
	if (node_type == "hue")            return new hue();
	if (node_type == "mask")           return new mask();
	if (node_type == "morphology")     return new morphology();
	if (node_type == "gray")           return new gray();
	if (node_type == "edge")           return new edge();
	if (node_type == "opposition")     return new opposition();
	if (node_type == "autosize")       return new autosize();
	return nullptr;
}
node* node_factory::create_node(std::string node_type, std::string node_id, std::string params) {
	if (node_type == "imageread")      { auto n = new imageread(node_id);      n->load_parameter(params); return n; }
	if (node_type == "imagederive")    { auto n = new imagederive(node_id);    n->load_parameter(params); return n; }
	if (node_type == "show_image")     { auto n = new show_image(node_id);     n->load_parameter(params); return n; }
	if (node_type == "zoom")           { auto n = new zoom(node_id);           n->load_parameter(params); return n; }
	if (node_type == "spin")           { auto n = new spin(node_id);           n->load_parameter(params); return n; }
	if (node_type == "tailor")         { auto n = new tailor(node_id);         n->load_parameter(params); return n; }
	if (node_type == "slur")           { auto n = new slur(node_id);           n->load_parameter(params); return n; }
	if (node_type == "sharpen")        { auto n = new sharpen(node_id);        n->load_parameter(params); return n; }
	if (node_type == "bright")         { auto n = new bright(node_id);         n->load_parameter(params); return n; }
	if (node_type == "hue")            { auto n = new hue(node_id);            n->load_parameter(params); return n; }
	if (node_type == "mask")           { auto n = new mask(node_id);           n->load_parameter(params); return n; }
	if (node_type == "morphology")     { auto n = new morphology(node_id);     n->load_parameter(params); return n; }
	if (node_type == "gray")           { auto n = new gray(node_id);           n->load_parameter(params); return n; }
	if (node_type == "edge")           { auto n = new edge(node_id);           n->load_parameter(params); return n; }
	if (node_type == "opposition")     { auto n = new opposition(node_id);     n->load_parameter(params); return n; }
	if (node_type == "autosize")       { auto n = new autosize(node_id);       n->load_parameter(params); return n; }
	return nullptr;
}
