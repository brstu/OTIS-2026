#include "Output.h"
#include <gtest/gtest.h>
#include <sstream>
#include <string>

namespace pid14 {
TEST(Export, OneRow) {
    Experiment c;
    c.steps = 1;
    std::ostringstream out;
    writeCsv(out, simulate(c));
    EXPECT_EQ(out.str(), "k,t_k,w,y_k,e_k,u_k,t_next,y_next,e_next,open_next\n"
                         "0,0,20,0,20,44,1,17.6,2.4,8\n");
}
TEST(Export, ZeroSteps) {
    Experiment c;
    c.mode = Mode::tolerance;
    c.target = 0;
    const auto r = simulate(c);
    std::ostringstream svg, csv;
    writeCsv(csv, r);
    writeSvg(svg, r);
    EXPECT_EQ(csv.str(), "k,t_k,w,y_k,e_k,u_k,t_next,y_next,e_next,open_next\n");
    EXPECT_EQ(svg.str().find("nan"), std::string::npos);
    EXPECT_NE(svg.str().find("</svg>"), std::string::npos);
}
TEST(Export, ThreeCurves) {
    std::ostringstream svg;
    writeSvg(svg, simulate(Experiment{}));
    for (const auto color : {"#1259ad","#178253","#c63838"}) {
        EXPECT_NE(svg.str().find(std::string("stroke='") + color + "'"), std::string::npos);
    }
}
TEST(Export, StopMessages) {
    EXPECT_STRNE(message(Stop::completed), message(Stop::reached));
    EXPECT_STRNE(message(Stop::exhausted), message(Stop::reached));
}
}
