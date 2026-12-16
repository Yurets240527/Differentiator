#include "tree.cpp"
#include "Parser.cpp"
#include "Diff.cpp"


int main(int argc, char*argv[])
{
    if (argc < 2) return  fprintf(stderr, "Too few args");

    Tree t = {};
    TreeCtor(&t, argv[1]);

    Print(t.root); printf("\n");

    Node_t* dif = Diff(t.root, NewVar("iks"));
    TreeDumpTexFormula(dif, "Diff.tex");

    dif = Simplify(dif);
    TreeDumpTexFormula(dif, "Simp.tex");

    dif = RemoveNeitral(dif);
    TreeDumpTexFormula(dif, "Removed.tex");

    TreeDumpPng(dif, "Diff.png");

    TreeFree(dif);
    TreeDtor(&t);
    VarTableFree();

    return 0;

}
