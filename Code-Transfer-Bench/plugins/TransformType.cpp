// trans-type Clang plugin
//

#include "TransformType.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cctype>
#include <regex>
#include <clang/Lex/Lexer.h>
#include <clang/AST/ParentMapContext.h>
#include <llvm/ADT/SmallString.h>
#include "../utilities/json.hpp"

using namespace clang;
using namespace std;
using namespace llvm;

nlohmann::json jf;
string funcName;
string parm_Name = "";
string type_Name = "";
string new_TypeName = "";
string OUTPUT_PATH = "";
string INPUT_CONFIG = "config_temp.json";
bool ENABLE_CHANGE = false;
bool ENABLE_FIELD_CHANGE = false;
int libcall_flag = 0;
static unordered_set<string> replacedTypeLocs;
static unordered_set<string> insertedOverloadKeys;
static unordered_set<string> insertedFunctionNames;
static unordered_set<string> insertedFunctionDecls;
static unordered_map<string, string> preservedFunctionBodies;
static unordered_map<string, string> preservedFunctionTexts;
static SourceLocation prototypeInsertLoc;
static bool prototypeInsertLocReady = false;

struct VarRule {
    string location;   // globalVar | localVar | parmVar
    string name;
    string func;       // empty for globals
    string file;
    string type;
    int line = -1;     // optional
};

struct CallRule {
    string callerFunc;
    string file;
    string targetCallee; // desired callee name
    int line = -1;
    int column = -1;
};

struct FieldRule {
    string record;
    int index = -1;
    string type;
};

vector<VarRule> varRules;
vector<CallRule> callRules;
vector<FieldRule> fieldRules;
vector<VarRule> returnRules;

string replaceX86Fp80WithLongDouble(string typeName)
{
    const string needle = "x86_fp80";
    const string replacement = "long double";
    size_t pos = 0;
    while ((pos = typeName.find(needle, pos)) != string::npos)
    {
        typeName.replace(pos, needle.size(), replacement);
        pos += replacement.size();
    }
    return typeName;
}

string trimSpaces(const string &s);
string stripHeaderPrefixFromCallName(const string &name);
bool parseBoolFlagValue(const string &value, bool &out);

string normalizeTypeForCompare(string typeName)
{
    return trimSpaces(replaceX86Fp80WithLongDouble(typeName));
}

string normalizeNewType(const string &oldType, string newType)
{
    // Avoid duplicate qualifiers when replacing only the base type.
    auto startsWithConst = [](const string &s) {
        return s.rfind("const ", 0) == 0;
    };
    if (startsWithConst(oldType) && startsWithConst(newType))
    {
        newType = newType.substr(strlen("const "));
    }
    return replaceX86Fp80WithLongDouble(newType);
}

string getSourceTextRaw(CharSourceRange range, ASTContext *astContext);
string getSourceTextPreferRewritten(CharSourceRange range, ASTContext *astContext);
string getFunctionSpecifiers(FunctionDecl *callee);
string getFileName(ASTContext *Context, FunctionDecl *val);
int getLineNumber(ASTContext *Context, SourceLocation loc);
string getNewReturnType(string funcName, string fileName, string typeName, int line);

string stripArraySuffix(const string &typeName)
{
    size_t bracket = typeName.find('[');
    if (bracket != string::npos)
        return typeName.substr(0, bracket);
    return typeName;
}

string preserveConstPrefix(const string &oldType, const string &newType)
{
    string result = newType;
    if (oldType.rfind("const ", 0) == 0 && newType.rfind("const ", 0) != 0)
        result = "const " + newType;
    while (result.rfind("const const ", 0) == 0)
        result = result.substr(strlen("const "));
    return result;
}

string stripLeadingConst(string typeName)
{
    while (typeName.rfind("const ", 0) == 0)
        typeName = typeName.substr(strlen("const "));
    return typeName;
}

string stripPointerSuffix(string typeName)
{
    while (!typeName.empty() && (typeName.back() == ' ' || typeName.back() == '*'))
    {
        if (typeName.back() == '*')
        {
            typeName.pop_back();
        }
        else
        {
            typeName.pop_back();
        }
    }
    return typeName;
}

string trimSpaces(const string &s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
        ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
        --end;
    return s.substr(start, end - start);
}

string stripHeaderPrefixFromCallName(const string &name)
{
    // Preserve namespace-qualified names like std::sqrt.
    if (name.find("::") != string::npos)
        return name;
    size_t pos = name.rfind(':');
    if (pos == string::npos)
        return name;
    if (pos + 1 >= name.size())
        return name;
    return name.substr(pos + 1);
}

bool parseBoolFlagValue(const string &value, bool &out)
{
    string v = value;
    for (char &c : v)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "1" || v == "true" || v == "on" || v == "yes")
    {
        out = true;
        return true;
    }
    if (v == "0" || v == "false" || v == "off" || v == "no")
    {
        out = false;
        return true;
    }
    return false;
}

bool isTupleType(const string &typeName)
{
    string t = trimSpaces(typeName);
    return !t.empty() && t.front() == '{' && t.back() == '}';
}

string normalizeTypeForSignature(string typeName)
{
    typeName = stripLeadingConst(normalizeTypeForCompare(typeName));
    string collapsed;
    bool prevSpace = false;
    for (char c : typeName)
    {
        if (std::isspace(static_cast<unsigned char>(c)))
        {
            if (!prevSpace)
                collapsed.push_back(' ');
            prevSpace = true;
            continue;
        }
        prevSpace = false;
        if ((c == '*' || c == '&') && !collapsed.empty() && collapsed.back() == ' ')
            collapsed.pop_back();
        collapsed.push_back(c);
    }
    return trimSpaces(collapsed);
}

bool isAggregateStorageType(const string &typeName)
{
    string t = normalizeTypeForSignature(typeName);
    return t.find('*') != string::npos || t.find('[') != string::npos;
}

string getFloatingStorageBaseType(string typeName)
{
    typeName = trimSpaces(stripLeadingConst(stripPointerSuffix(stripArraySuffix(normalizeTypeForCompare(typeName)))));
    if (typeName == "float" || typeName == "double" || typeName == "long double" ||
        typeName == "_Float16" || typeName == "__fp16" || typeName == "__half")
        return typeName;
    return "";
}

bool shouldPreferCallerStorageTypeAtCallEdge(const string &actualType, const string &desiredType)
{
    if (normalizeTypeForSignature(actualType) == normalizeTypeForSignature(desiredType))
        return false;
    if (!isAggregateStorageType(actualType) || !isAggregateStorageType(desiredType))
        return false;
    string actualBase = getFloatingStorageBaseType(actualType);
    string desiredBase = getFloatingStorageBaseType(desiredType);
    if (actualBase.empty() || desiredBase.empty())
        return false;
    return actualBase != desiredBase;
}

string applyTypeReplacement(const string &exprType, const string &oldType, const string &newType)
{
    string baseOld = stripLeadingConst(stripPointerSuffix(stripArraySuffix(oldType)));
    string baseNew = stripLeadingConst(stripPointerSuffix(stripArraySuffix(newType)));
    if (baseOld.empty() || baseNew.empty())
        return exprType;
    string result = exprType;
    size_t pos = result.find(baseOld);
    if (pos == string::npos)
        return exprType;
    result.replace(pos, baseOld.size(), baseNew);
    return result;
}

bool containsIdentifier(const string &text, const string &name)
{
    if (name.empty())
        return false;
    size_t pos = 0;
    while ((pos = text.find(name, pos)) != string::npos)
    {
        bool leftOk = (pos == 0) ||
                      !(isalnum(static_cast<unsigned char>(text[pos - 1])) || text[pos - 1] == '_');
        size_t after = pos + name.size();
        bool rightOk = (after >= text.size()) ||
                       !(isalnum(static_cast<unsigned char>(text[after])) || text[after] == '_');
        if (leftOk && rightOk)
            return true;
        pos = after;
    }
    return false;
}

string ensureParamNameInReplacement(const string &replacement, const string &paramName, const string &rangeText)
{
    if (paramName.empty())
        return replacement;
    if (!containsIdentifier(rangeText, paramName))
        return replacement;
    if (containsIdentifier(replacement, paramName))
        return replacement;
    if (!replacement.empty() && replacement.back() == ' ')
        return replacement + paramName;
    return replacement + " " + paramName;
}

static int countPointerDepth(string typeName)
{
    int depth = 0;
    for (char c : typeName)
    {
        if (c == '*')
            ++depth;
    }
    return depth;
}

static string buildPointerTypeString(const string &baseType, int pointerDepth)
{
    string result = trimSpaces(baseType);
    for (int i = 0; i < pointerDepth; ++i)
        result += "*";
    return result;
}

static string escapeRegex(const string &text)
{
    static const regex special(R"([-[\]{}()*+?.,\^$|#\s])");
    return regex_replace(text, special, R"(\$&)");
}

static string rewriteAllocationInitializerText(const string &initText,
                                               const string &oldType,
                                               const string &newType)
{
    string rewritten = initText;
    string oldBase = trimSpaces(stripLeadingConst(stripPointerSuffix(stripArraySuffix(oldType))));
    string newBase = trimSpaces(stripLeadingConst(stripPointerSuffix(stripArraySuffix(newType))));
    int oldPtrDepth = countPointerDepth(oldType);
    int newPtrDepth = countPointerDepth(newType);
    if (oldBase.empty() || newBase.empty())
        return rewritten;
    if (oldBase == newBase && oldPtrDepth == newPtrDepth)
        return rewritten;

    if (newPtrDepth > 0)
    {
        string oldPtrType = buildPointerTypeString(oldBase, std::max(oldPtrDepth, 1));
        string newPtrType = buildPointerTypeString(newBase, newPtrDepth);
        regex castPattern("\\(\\s*" + escapeRegex(oldPtrType) + "\\s*\\)");
        rewritten = regex_replace(rewritten, castPattern, "(" + newPtrType + ")");
    }

    regex oldSizeofPattern("sizeof\\s*\\(\\s*" + escapeRegex(oldBase) + "\\s*\\)");
    rewritten = regex_replace(rewritten, oldSizeofPattern, "sizeof(" + newBase + ")");

    return rewritten;
}

static void rewriteAllocatorInitializerForVar(VarDecl *val,
                                              const string &oldType,
                                              const string &newType,
                                              ASTContext *astContext)
{
    if (!val || !val->hasInit())
        return;
    const Expr *init = val->getInit();
    if (!init)
        return;
    CharSourceRange initRange = CharSourceRange::getTokenRange(init->getSourceRange());
    string initText = getSourceTextPreferRewritten(initRange, astContext);
    if (initText.find("calloc") == string::npos &&
        initText.find("malloc") == string::npos &&
        initText.find("realloc") == string::npos)
    {
        return;
    }

    string rewritten = rewriteAllocationInitializerText(initText, oldType, newType);
    if (rewritten != initText)
        rewriter.ReplaceText(initRange, rewritten);
}

static bool rewriteAllocatorDeclStmtForVar(VarDecl *val,
                                           const string &oldType,
                                           const string &newType,
                                           ASTContext *astContext)
{
    if (!val || !val->hasInit())
        return false;
    const Expr *init = val->getInit();
    if (!init)
        return false;

    CharSourceRange initRange = CharSourceRange::getTokenRange(init->getSourceRange());
    string initText = getSourceTextPreferRewritten(initRange, astContext);
    if (initText.find("calloc") == string::npos &&
        initText.find("malloc") == string::npos &&
        initText.find("realloc") == string::npos)
    {
        return false;
    }

    auto parents = astContext->getParents(*val);
    for (const auto &parent : parents)
    {
        const DeclStmt *declSt = parent.get<DeclStmt>();
        if (!declSt || !declSt->isSingleDecl())
            continue;

        string rewrittenInit = rewriteAllocationInitializerText(initText, oldType, newType);
        if (rewrittenInit == initText)
            return false;

        string storage = "";
        switch (val->getStorageClass())
        {
        case SC_Static:
            storage = "static ";
            break;
        case SC_Extern:
            storage = "extern ";
            break;
        case SC_Register:
            storage = "register ";
            break;
        case SC_Auto:
            storage = "auto ";
            break;
        default:
            break;
        }

        string declText = storage + trimSpaces(newType) + " " + val->getNameAsString() + " = " + rewrittenInit + ";";
        CharSourceRange declRange = CharSourceRange::getTokenRange(declSt->getSourceRange());
        rewriter.ReplaceText(declRange, declText);
        return true;
    }
    return false;
}

string stripTrailingParamName(string typeName, const string &paramName)
{
    if (paramName.empty())
        return typeName;
    string t = trimSpaces(typeName);
    size_t namePos = t.rfind(paramName);
    if (namePos == string::npos || namePos + paramName.size() != t.size())
        return typeName;
    if (namePos == 0)
        return typeName;
    char prev = t[namePos - 1];
    if (std::isspace(static_cast<unsigned char>(prev)) || prev == '*')
    {
        t = trimSpaces(t.substr(0, namePos));
        return t;
    }
    return typeName;
}

string buildOverloadKey(FunctionDecl *callee, const vector<string> &paramTypes, ASTContext *astContext)
{
    SourceManager &SM = astContext->getSourceManager();
    string file = SM.getFilename(callee->getLocation()).str();
    string key = file + ":" + callee->getNameAsString() + "(";
    for (size_t i = 0; i < paramTypes.size(); ++i)
    {
        if (i > 0)
            key += ",";
        key += normalizeTypeForSignature(paramTypes[i]);
    }
    key += ")";
    return key;
}

string buildWrapperKeyByName(FunctionDecl *callee, const string &wrapperName, const vector<string> &paramTypes, ASTContext *astContext)
{
    SourceManager &SM = astContext->getSourceManager();
    string file = SM.getFilename(callee->getLocation()).str();
    string key = file + ":" + wrapperName + "(";
    for (size_t i = 0; i < paramTypes.size(); ++i)
    {
        if (i > 0)
            key += ",";
        key += normalizeTypeForSignature(paramTypes[i]);
    }
    key += ")";
    return key;
}

string buildFunctionNameKey(FunctionDecl *callee, const string &name, ASTContext *astContext)
{
    SourceManager &SM = astContext->getSourceManager();
    string file = SM.getFilename(callee->getLocation()).str();
    return file + ":" + name;
}

string buildFunctionPrototype(FunctionDecl *callee, const string &name, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    if (!callee)
        return "";
    string spec = getFunctionSpecifiers(callee);
    string returnType;
    if (astContext)
    {
        SourceRange retRange = callee->getReturnTypeSourceRange();
        if (retRange.isValid())
        {
            CharSourceRange retCharRange = CharSourceRange::getTokenRange(retRange);
            returnType = trimSpaces(getSourceTextPreferRewritten(retCharRange, astContext));
        }
    }
    if (returnType.empty())
        returnType = callee->getReturnType().getAsString();
    if (astContext)
    {
        string fileName = getFileName(astContext, callee);
        if (!fileName.empty())
        {
            int line = getLineNumber(astContext, callee->getLocation());
            string oldReturn = callee->getReturnType().getAsString();
            string newReturn = getNewReturnType(callee->getNameAsString(), fileName, oldReturn, line);
            if (!newReturn.empty())
                returnType = normalizeNewType(oldReturn, newReturn);
        }
    }
    vector<string> paramDecls;
    for (size_t i = 0; i < desiredParamTypes.size(); ++i)
    {
        string paramName = "p" + std::to_string(i);
        string desiredType = desiredParamTypes[i];
        if (desiredType.empty())
            desiredType = callee->getParamDecl(i)->getType().getAsString();
        paramDecls.push_back(desiredType + " " + paramName);
    }
    string proto = spec + returnType + " " + name + "(";
    for (size_t i = 0; i < paramDecls.size(); ++i)
    {
        if (i > 0)
            proto += ", ";
        proto += paramDecls[i];
    }
    proto += ");\n";
    return proto;
}

void initPrototypeInsertLoc(ASTContext *astContext)
{
    if (prototypeInsertLocReady)
        return;
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation best;
    unsigned bestOff = 0;
    bool found = false;
    TranslationUnitDecl *tu = astContext->getTranslationUnitDecl();
    for (Decl *decl : tu->decls())
    {
        auto *fd = dyn_cast<FunctionDecl>(decl);
        if (!fd || !fd->hasBody())
            continue;
        SourceLocation loc = SM.getSpellingLoc(fd->getBeginLoc());
        if (!loc.isValid() || !SM.isWrittenInMainFile(loc))
            continue;
        unsigned off = SM.getFileOffset(loc);
        if (!found || off < bestOff)
        {
            best = loc;
            bestOff = off;
            found = true;
        }
    }
    if (!found)
        best = SM.getLocForStartOfFile(SM.getMainFileID());
    prototypeInsertLoc = best;
    prototypeInsertLocReady = true;
}

void insertFunctionPrototype(FunctionDecl *callee, const string &name, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    // Temporarily disable prototype insertion to avoid crashes in set tracking.
    return;
    initPrototypeInsertLoc(astContext);
    if (!prototypeInsertLoc.isValid())
        return;
    string key = buildFunctionNameKey(callee, name, astContext) + ":decl";
    if (insertedFunctionDecls.count(key))
        return;
    string proto = buildFunctionPrototype(callee, name, desiredParamTypes, astContext);
    if (proto.empty())
        return;
    rewriter.InsertText(prototypeInsertLoc, proto, true, true);
    insertedFunctionDecls.insert(key);
}

bool hasMatchingOverload(FunctionDecl *callee, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    DeclContext *dc = callee->getDeclContext();
    if (!dc)
        return false;
    auto lookup = dc->lookup(callee->getDeclName());
    if (lookup.empty())
        return false;
    for (NamedDecl *decl : lookup)
    {
        FunctionDecl *fd = dyn_cast<FunctionDecl>(decl);
        if (!fd)
            continue;
        if (fd->getNumParams() != desiredParamTypes.size())
            continue;
        bool allMatch = true;
        for (size_t i = 0; i < desiredParamTypes.size(); ++i)
        {
            string paramType = fd->getParamDecl(i)->getType().getAsString();
            if (normalizeTypeForSignature(paramType) != normalizeTypeForSignature(desiredParamTypes[i]))
            {
                allMatch = false;
                break;
            }
        }
        if (allMatch)
            return true;
    }
    return false;
}

bool hasMatchingFunctionByName(FunctionDecl *callee, const string &name, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    DeclContext *dc = callee->getDeclContext();
    if (!dc)
        return false;
    IdentifierInfo &ident = astContext->Idents.get(name);
    DeclarationName declName(&ident);
    auto lookup = dc->lookup(declName);
    if (lookup.empty())
        return false;
    for (NamedDecl *decl : lookup)
    {
        FunctionDecl *fd = dyn_cast<FunctionDecl>(decl);
        if (!fd)
            continue;
        if (fd->getNumParams() != desiredParamTypes.size())
            continue;
        bool allMatch = true;
        for (size_t i = 0; i < desiredParamTypes.size(); ++i)
        {
            string paramType = fd->getParamDecl(i)->getType().getAsString();
            if (normalizeTypeForSignature(paramType) != normalizeTypeForSignature(desiredParamTypes[i]))
            {
                allMatch = false;
                break;
            }
        }
        if (allMatch)
            return true;
    }
    return false;
}

bool hasAnyFunctionByName(FunctionDecl *callee, const string &name, ASTContext *astContext)
{
    DeclContext *dc = callee->getDeclContext();
    if (!dc)
        return false;
    IdentifierInfo &ident = astContext->Idents.get(name);
    DeclarationName declName(&ident);
    auto lookup = dc->lookup(declName);
    if (lookup.empty())
        return false;
    for (NamedDecl *decl : lookup)
    {
        if (isa<FunctionDecl>(decl))
            return true;
    }
    return false;
}

string buildWrapperFunction(FunctionDecl *callee, const vector<string> &desiredParamTypes)
{
    if (!callee || callee->getNumParams() != desiredParamTypes.size())
        return "";
    string storage = "";
    if (callee->getStorageClass() == SC_Static)
        storage = "static ";
    string returnType = callee->getReturnType().getAsString();
    string funcName = callee->getNameAsString();
    vector<string> paramDecls;
    vector<string> callArgs;
    for (size_t i = 0; i < desiredParamTypes.size(); ++i)
    {
        string paramName = "p" + std::to_string(i);
        string desiredType = desiredParamTypes[i];
        if (desiredType.empty())
            desiredType = callee->getParamDecl(i)->getType().getAsString();
        paramDecls.push_back(desiredType + " " + paramName);
        string paramType = callee->getParamDecl(i)->getType().getAsString();
        if (normalizeTypeForSignature(paramType) == normalizeTypeForSignature(desiredType))
            callArgs.push_back(paramName);
        else
            callArgs.push_back("(" + paramType + ")" + paramName);
    }

    string wrapper = storage + returnType + " " + funcName + "(";
    for (size_t i = 0; i < paramDecls.size(); ++i)
    {
        if (i > 0)
            wrapper += ", ";
        wrapper += paramDecls[i];
    }
    wrapper += ") {\n  ";
    string callExpr = funcName + "(";
    for (size_t i = 0; i < callArgs.size(); ++i)
    {
        if (i > 0)
            callExpr += ", ";
        callExpr += callArgs[i];
    }
    callExpr += ")";
    if (callee->getReturnType()->isVoidType())
        wrapper += callExpr + ";\n";
    else
        wrapper += "return " + callExpr + ";\n";
    wrapper += "}\n\n";
    return wrapper;
}

string getFunctionSpecifiers(FunctionDecl *callee)
{
    if (!callee)
        return "";
    string spec;
    switch (callee->getStorageClass())
    {
    case SC_Static:
        spec += "static ";
        break;
    case SC_Extern:
        spec += "extern ";
        break;
    case SC_Register:
        spec += "register ";
        break;
    case SC_Auto:
        spec += "auto ";
        break;
    default:
        break;
    }
    if (callee->isInlineSpecified())
        spec += "inline ";
    return spec;
}

string buildClonedFunctionWithName(FunctionDecl *callee, const string &newName, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    if (!callee || !callee->hasBody() || callee->getNumParams() != desiredParamTypes.size())
        return "";
    string oldName = callee->getNameAsString();
    string desiredReturnType = callee->getReturnType().getAsString();
    if (astContext)
    {
        string fileName = getFileName(astContext, callee);
        if (!fileName.empty())
        {
            int line = getLineNumber(astContext, callee->getLocation());
            string oldReturn = callee->getReturnType().getAsString();
            string newReturn = getNewReturnType(callee->getNameAsString(), fileName, oldReturn, line);
            if (!newReturn.empty())
                desiredReturnType = normalizeNewType(oldReturn, newReturn);
        }
    }
    vector<string> paramDecls;
    for (size_t i = 0; i < desiredParamTypes.size(); ++i)
    {
        string paramName = callee->getParamDecl(i)->getNameAsString();
        if (paramName.empty())
            paramName = "p" + std::to_string(i);
        string desiredType = desiredParamTypes[i];
        if (desiredType.empty())
            desiredType = callee->getParamDecl(i)->getType().getAsString();
        paramDecls.push_back(desiredType + " " + paramName);
    }

    string header;
    string functionKey = buildFunctionNameKey(callee, oldName, astContext);
    auto buildHeaderFromSignature = [&](const string &signatureText) -> string {
        auto findFunctionNameToken = [&](const string &text, const string &name) -> size_t {
            size_t pos = 0;
            while ((pos = text.find(name, pos)) != string::npos)
            {
                bool leftOk = (pos == 0) ||
                              !(isalnum(static_cast<unsigned char>(text[pos - 1])) || text[pos - 1] == '_');
                size_t after = pos + name.size();
                bool rightOk = (after >= text.size()) ||
                               !(isalnum(static_cast<unsigned char>(text[after])) || text[after] == '_');
                if (leftOk && rightOk)
                {
                    size_t look = after;
                    while (look < text.size() && isspace(static_cast<unsigned char>(text[look])))
                        ++look;
                    if (look < text.size() && text[look] == '(')
                        return pos;
                }
                pos = after;
            }
            return string::npos;
        };

        size_t namePos = findFunctionNameToken(signatureText, oldName);
        if (namePos == string::npos)
            return "";
        size_t lparen = signatureText.find('(', namePos + oldName.size());
        size_t rparen = signatureText.rfind(')');
        if (lparen == string::npos || rparen == string::npos || rparen <= lparen)
            return "";
        string prefix = signatureText.substr(0, namePos);
        string suffix = signatureText.substr(rparen + 1);
        string built = prefix + newName + "(";
        for (size_t i = 0; i < paramDecls.size(); ++i)
        {
            if (i > 0)
                built += ", ";
            built += paramDecls[i];
        }
        built += ")" + suffix;
        return built;
    };

    string cachedFunctionText;
    auto cachedFunction = preservedFunctionTexts.find(functionKey);
    if (cachedFunction != preservedFunctionTexts.end())
        cachedFunctionText = cachedFunction->second;

    if (!cachedFunctionText.empty())
    {
        size_t bracePos = cachedFunctionText.find('{');
        if (bracePos != string::npos)
            header = buildHeaderFromSignature(cachedFunctionText.substr(0, bracePos));
    }

    SourceManager &SM = astContext->getSourceManager();
    SourceLocation beginLoc = SM.getSpellingLoc(callee->getBeginLoc());
    SourceLocation bodyBegin = SM.getSpellingLoc(callee->getBody()->getBeginLoc());
    if (header.empty() && beginLoc.isValid() && bodyBegin.isValid() && SM.isWrittenInMainFile(beginLoc))
    {
        CharSourceRange signatureRange = CharSourceRange::getCharRange(beginLoc, bodyBegin);
        string signatureText = getSourceTextPreferRewritten(signatureRange, astContext);
        if (!signatureText.empty())
            header = buildHeaderFromSignature(signatureText);
    }
    if (header.empty())
    {
        string spec = getFunctionSpecifiers(callee);
        header = spec + desiredReturnType + " " + newName + "(";
        for (size_t i = 0; i < paramDecls.size(); ++i)
        {
            if (i > 0)
                header += ", ";
            header += paramDecls[i];
        }
        header += ") ";
    }
    else
    {
        auto findFunctionNameToken = [&](const string &text, const string &name) -> size_t {
            size_t pos = 0;
            while ((pos = text.find(name, pos)) != string::npos)
            {
                bool leftOk = (pos == 0) ||
                              !(isalnum(static_cast<unsigned char>(text[pos - 1])) || text[pos - 1] == '_');
                size_t after = pos + name.size();
                bool rightOk = (after >= text.size()) ||
                               !(isalnum(static_cast<unsigned char>(text[after])) || text[after] == '_');
                if (leftOk && rightOk)
                    return pos;
                pos = after;
            }
            return string::npos;
        };
        size_t namePos = findFunctionNameToken(header, newName);
        if (namePos != string::npos)
        {
            string spec = getFunctionSpecifiers(callee);
            header = spec + desiredReturnType + " " + header.substr(namePos);
        }
    }

    CharSourceRange bodyRange = CharSourceRange::getTokenRange(callee->getBody()->getSourceRange());
    string bodyKey = functionKey + ":body";
    string bodyText;
    if (!cachedFunctionText.empty())
    {
        size_t bracePos = cachedFunctionText.find('{');
        if (bracePos != string::npos)
            bodyText = cachedFunctionText.substr(bracePos);
    }
    if (bodyText.empty())
    {
        auto cachedBody = preservedFunctionBodies.find(bodyKey);
        if (cachedBody != preservedFunctionBodies.end())
            bodyText = cachedBody->second;
    }
    if (bodyText.empty())
        bodyText = getSourceTextPreferRewritten(bodyRange, astContext);
    if (bodyText.empty())
        return "";
    if (header.find('{') != string::npos)
    {
        size_t i = 0;
        while (i < bodyText.size() && (bodyText[i] == ' ' || bodyText[i] == '\t' || bodyText[i] == '\n' || bodyText[i] == '\r'))
            ++i;
        if (i < bodyText.size() && bodyText[i] == '{')
            bodyText.erase(0, i + 1);
    }

    string replacedBody = bodyText;
    size_t pos = 0;
    while ((pos = replacedBody.find(oldName, pos)) != string::npos)
    {
        bool leftOk = (pos == 0) || !(isalnum(static_cast<unsigned char>(replacedBody[pos - 1])) || replacedBody[pos - 1] == '_');
        size_t after = pos + oldName.size();
        bool rightOk = (after >= replacedBody.size()) || !(isalnum(static_cast<unsigned char>(replacedBody[after])) || replacedBody[after] == '_');
        if (leftOk && rightOk)
        {
            replacedBody.replace(pos, oldName.size(), newName);
            pos += newName.size();
        }
        else
        {
            pos += oldName.size();
        }
    }

    return header + replacedBody + "\n\n";
}

string pickClonedFunctionName(FunctionDecl *callee, const vector<string> &desiredParamTypes, ASTContext *astContext)
{
    string base = callee->getNameAsString();
    for (int i = 1; i <= 9999; ++i)
    {
        string candidate = base + "_" + std::to_string(i);
        if (candidate == base)
            continue;
        string nameKey = buildFunctionNameKey(callee, candidate, astContext);
        if (insertedFunctionNames.count(nameKey))
            continue;
        if (hasAnyFunctionByName(callee, candidate, astContext))
        {
            if (hasMatchingFunctionByName(callee, candidate, desiredParamTypes, astContext))
                return candidate;
            continue;
        }
        string key = buildWrapperKeyByName(callee, candidate, desiredParamTypes, astContext);
        if (insertedOverloadKeys.count(key))
            continue;
        return candidate;
    }
    return "";
}

string ensureTrailingSpaceIfNeeded(const string &replacement, CharSourceRange range, ASTContext *astContext)
{
    string result = replacement;
    SourceManager &SM = astContext->getSourceManager();
    bool invalid = false;
    const char *endBuf = SM.getCharacterData(range.getEnd(), &invalid);
    if (!invalid)
    {
        char endChar = *endBuf;
        if (endChar == ' ' || endChar == '\t' || endChar == '\n' || endChar == '\r')
        {
            if (result.empty() || result.back() != ' ')
                result.push_back(' ');
            return result;
        }
    }
    if (!result.empty() && result.back() != ' ')
    {
        SourceLocation after = Lexer::getLocForEndOfToken(range.getEnd(), 0, SM, astContext->getLangOpts());
        if (after.isValid())
        {
            const char *buf = SM.getCharacterData(after, &invalid);
            if (!invalid)
            {
                char c = *buf;
                if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
                {
                    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
                        result.push_back(' ');
                }
            }
        }
    }
    return result;
}

void ensureSpaceBeforeIdentifier(SourceLocation nameLoc, ASTContext *astContext)
{
    if (!nameLoc.isValid())
        return;
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation spelling = SM.getSpellingLoc(nameLoc);
    if (!spelling.isValid())
        return;
    bool invalid = false;
    FileID fid = SM.getFileID(spelling);
    if (fid.isInvalid())
        return;
    StringRef buffer = SM.getBufferData(fid, &invalid);
    if (invalid || buffer.empty())
        return;
    const char *buf = SM.getCharacterData(spelling, &invalid);
    if (invalid || buf == nullptr)
        return;
    if (buf <= buffer.data())
        return;
    char prev = *(buf - 1);
    if (prev == ' ' || prev == '\t' || prev == '\n' || prev == '\r')
        return;
    if (prev == '*' || prev == '&' || prev == '(' || prev == '[' || prev == ',')
        return;
    if ((prev >= 'a' && prev <= 'z') || (prev >= 'A' && prev <= 'Z') || (prev >= '0' && prev <= '9') || prev == '_')
        rewriter.InsertText(nameLoc, " ", true, true);
}

int jsonToInt(const nlohmann::json &j)
{
    if (j.is_number_integer())
    {
        return j.get<int>();
    }
    if (j.is_string())
    {
        return std::atoi(j.get<std::string>().c_str());
    }
    return -1;
}

size_t countSubString(const string &str, const string &sub)
{
    size_t ret = 0;
    size_t loc = str.find(sub);
    while (loc != string::npos)
    {
        ++ret;
        loc = str.find(sub, loc + 1);
    }
    return ret;
}

string locKey(SourceLocation loc, ASTContext *astContext)
{
    if (!loc.isValid())
        return "";
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation spelling = SM.getSpellingLoc(loc);
    if (!spelling.isValid())
        return "";
    FileID fid = SM.getFileID(spelling);
    if (fid.isInvalid())
        return "";
    string file = SM.getFilename(spelling).str();
    unsigned offset = SM.getFileOffset(spelling);
    return file + ":" + std::to_string(offset);
}

string getSourceTextRaw(CharSourceRange range, ASTContext *astContext)
{
    SourceManager &SM = astContext->getSourceManager();
    return Lexer::getSourceText(range, SM, astContext->getLangOpts()).str();
}

string getSourceTextPreferRewritten(CharSourceRange range, ASTContext *astContext)
{
    string rewritten = rewriter.getRewrittenText(range.getAsRange());
    if (!rewritten.empty())
        return rewritten;
    return getSourceTextRaw(range, astContext);
}

string ltrim(const string &s)
{
    size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r'))
        ++i;
    return s.substr(i);
}
static clang::TypeLoc getBaseTypeLoc(clang::TypeLoc TL)
{
    clang::TypeLoc cur = TL;
    while (true)
    {
        if (auto ATL = cur.getAs<clang::ArrayTypeLoc>())
        {
            cur = ATL.getElementLoc();
            continue;
        }
        if (auto PTL = cur.getAs<clang::PointerTypeLoc>())
        {
            cur = PTL.getPointeeLoc();
            continue;
        }
        if (auto ATL = cur.getAs<clang::AttributedTypeLoc>())
        {
            cur = ATL.getModifiedLoc();
            continue;
        }
        break;
    }
    return cur;
}

void PrintSourceRange(SourceRange range, ASTContext *astContext)
{
    PRINT_DEBUG_MESSAGE("\toffset: " << astContext->getSourceManager().getFileOffset(range.getBegin()) << " " << astContext->getSourceManager().getFileOffset(range.getEnd()));
}

void PrintStatement(string prefix, const Stmt *st, ASTContext *astContext)
{
    std::string statementText;
    raw_string_ostream wrap(statementText);
    st->printPretty(wrap, NULL, PrintingPolicy(astContext->getLangOpts()));
    PRINT_DEBUG_MESSAGE(prefix << st->getStmtClassName() << ", " << statementText);
    PrintSourceRange(st->getSourceRange(), astContext);
}

string getFileName(ASTContext *Context, VarDecl *val)
{
    SourceManager &SrcMgr = Context->getSourceManager();
    auto Entry = SrcMgr.getFileEntryRefForID(SrcMgr.getFileID(val->getLocation()));
    if (!Entry)
    {
        return "";
    }
    string FileName = basename(Entry->getName().str());
    return FileName;
}

string getFileName(ASTContext *Context, DeclRefExpr *val)
{
    SourceManager &SrcMgr = Context->getSourceManager();
    auto Entry = SrcMgr.getFileEntryRefForID(SrcMgr.getFileID(val->getLocation()));
    if (!Entry)
    {
        return "";
    }
    string FileName = basename(Entry->getName().str());
    return FileName;
}

string getFileName(ASTContext *Context, FieldDecl *val)
{
    SourceManager &SrcMgr = Context->getSourceManager();
    auto Entry = SrcMgr.getFileEntryRefForID(SrcMgr.getFileID(val->getLocation()));
    if (!Entry)
    {
        return "";
    }
    string FileName = basename(Entry->getName().str());
    return FileName;
}

string getFileName(ASTContext *Context, FunctionDecl *val)
{
    SourceManager &SrcMgr = Context->getSourceManager();
    auto Entry = SrcMgr.getFileEntryRefForID(SrcMgr.getFileID(val->getLocation()));
    if (!Entry)
    {
        return "";
    }
    string FileName = basename(Entry->getName().str());
    return FileName;
}

int getLineNumber(ASTContext *Context, SourceLocation loc)
{
    return Context->getSourceManager().getSpellingLineNumber(loc);
}

static bool findVarRuleType(string valueName,
                            string funcName,
                            string fileName,
                            string location,
                            int line,
                            string &matchedType)
{
    for (const auto &rule : varRules) {
        if (rule.location != location) continue;
        if (basename(rule.file) != fileName) continue;
        if (!rule.func.empty() && rule.func != funcName) continue;
        if (rule.name != valueName) continue;
        if (rule.line > 0 && line > 0 && rule.line != line) continue;
        matchedType = rule.type;
        return true;
    }
    matchedType.clear();
    return false;
}

string getNewType(string valueName, string typeName, string funcName, string fileName, string location, int line)
{
    string matchedType;
    if (!findVarRuleType(valueName, funcName, fileName, location, line, matchedType))
        return "";
    string normTypeName = normalizeTypeForCompare(typeName);
    if (normalizeTypeForCompare(matchedType) == normTypeName)
        return "";
    return matchedType;
}

string getConfiguredTypeRaw(string valueName, string funcName, string fileName, string location, int line)
{
    string matchedType;
    if (!findVarRuleType(valueName, funcName, fileName, location, line, matchedType))
        return "";
    return matchedType;
}

string getNewReturnType(string funcName, string fileName, string typeName, int line)
{
    string normTypeName = normalizeTypeForCompare(typeName);
    for (const auto &rule : returnRules) {
        if (!rule.func.empty() && rule.func != funcName) continue;
        if (basename(rule.file) != fileName) continue;
        if (rule.line > 0 && line > 0 && rule.line != line) continue;
        if (isTupleType(rule.type)) return "";
        if (normalizeTypeForCompare(rule.type) == normTypeName) return "";
        return rule.type;
    }
    return "";
}

string getNewCallTarget(string callerFunc, string fileName, string currentCallee, int line, int column)
{
    for (const auto &rule : callRules) {
        if (rule.callerFunc != callerFunc) continue;
        if (basename(rule.file) != fileName) continue;
        if (rule.line > 0 && line > 0 && rule.line != line) continue;
        if (rule.column > 0 && column > 0 && rule.column != column) continue;
        if (rule.targetCallee == currentCallee) return "";
        return rule.targetCallee;
    }
    return "";
}

string replaceDoubleWithFloat(const string &typeName)
{
    string res = typeName;
    size_t pos = res.find("double");
    if (pos != string::npos)
    {
        res.replace(pos, strlen("double"), "float");
    }
    return res;
}

string getNewFieldType(string fieldName, string recordName, int fieldIndex, string typeName, string fileName)
{
    string normTypeName = normalizeTypeForCompare(typeName);
    for (const auto &rule : fieldRules) {
        if (!recordName.empty() && !rule.record.empty() && rule.record != recordName) continue;
        if (rule.index >= 0 && fieldIndex != rule.index) continue;
        // Handle pointer placeholder: "*" means convert floating-pointer base to float
        if (rule.type == "*")
        {
            string candidate = replaceDoubleWithFloat(typeName);
            if (candidate == typeName)
                return "";
            return candidate;
        }
        // Skip integer placeholders
        if (rule.type == "integer") continue;
        if (normalizeTypeForCompare(rule.type) == normTypeName) return "";
        return rule.type;
    }
    return "";
}

string getExprTypeAfterTransform(Expr *expr, ASTContext *astContext, const string &callerFunc)
{
    if (!expr)
        return "";
    Expr *base = expr->IgnoreParenImpCasts();
    if (auto *unOp = dyn_cast<UnaryOperator>(base))
    {
        if (unOp->getOpcode() == UO_AddrOf)
        {
            Expr *subExpr = unOp->getSubExpr()->IgnoreParenImpCasts();
            if (auto *declRef = dyn_cast<DeclRefExpr>(subExpr))
            {
                if (auto *var = dyn_cast<VarDecl>(declRef->getDecl()))
                {
                    string exprType = expr->getType().getAsString();
                    string oldType = var->getType().getAsString();
                    string fileName = getFileName(astContext, var);
                    if (fileName.empty())
                        return exprType;
                    int line = getLineNumber(astContext, var->getLocation());
                    string location = var->hasGlobalStorage() ? "globalVar" : "localVar";
                    if (isa<ParmVarDecl>(var))
                        location = "parmVar";
                    string newType = getNewType(var->getNameAsString(), oldType, callerFunc, fileName, location, line);
                    if (newType.empty())
                        return exprType;
                    newType = normalizeNewType(oldType, newType);
                    return applyTypeReplacement(exprType, oldType, newType);
                }
            }
        }
    }
    if (auto *declRef = dyn_cast<DeclRefExpr>(base))
    {
        if (auto *var = dyn_cast<VarDecl>(declRef->getDecl()))
        {
            string exprType = expr->getType().getAsString();
            string oldType = var->getType().getAsString();
            string fileName = getFileName(astContext, var);
            if (fileName.empty())
                return exprType;
            int line = getLineNumber(astContext, var->getLocation());
            string location = var->hasGlobalStorage() ? "globalVar" : "localVar";
            if (isa<ParmVarDecl>(var))
                location = "parmVar";
            string newType = getNewType(var->getNameAsString(), oldType, callerFunc, fileName, location, line);
            if (newType.empty())
                return exprType;
            newType = normalizeNewType(oldType, newType);
            return applyTypeReplacement(exprType, oldType, newType);
        }
    }
    if (auto *member = dyn_cast<MemberExpr>(base))
    {
        if (auto *field = dyn_cast<FieldDecl>(member->getMemberDecl()))
        {
            string exprType = expr->getType().getAsString();
            string oldType = field->getType().getAsString();
            string recordName = "";
            if (const RecordDecl *parent = field->getParent())
                recordName = parent->getNameAsString();
            string fileName = getFileName(astContext, field);
            if (fileName.empty())
                return exprType;
            int fieldIndex = static_cast<int>(field->getFieldIndex());
            string newType = getNewFieldType(field->getNameAsString(), recordName, fieldIndex, oldType, fileName);
            if (newType.empty())
                return exprType;
            newType = normalizeNewType(oldType, newType);
            return applyTypeReplacement(exprType, oldType, newType);
        }
    }
    return expr->getType().getAsString();
}

string getConfiguredParamTypeForCallee(FunctionDecl *callee, unsigned index, ASTContext *astContext)
{
    if (!callee || index >= callee->getNumParams() || !astContext)
        return "";
    ParmVarDecl *param = callee->getParamDecl(index);
    if (!param)
        return "";
    string fileName = getFileName(astContext, param);
    if (fileName.empty())
        return "";
    string oldType = param->getOriginalType().getAsString();
    string newType = getConfiguredTypeRaw(param->getNameAsString(),
                                          callee->getNameAsString(),
                                          fileName,
                                          "parmVar",
                                          getLineNumber(astContext, param->getLocation()));
    if (newType.empty())
        return "";
    return stripTrailingParamName(normalizeNewType(oldType, newType), param->getNameAsString());
}

string basename(std::string path)
{
    return std::string(std::find_if(path.rbegin(), path.rend(), MatchPathSeparator()).base(), path.end());
}

string stripExtension(const string &name)
{
    size_t pos = name.rfind('.');
    if (pos == string::npos)
        return name;
    return name.substr(0, pos);
}

FloatingPointTypeInfo DissectFloatingPointType(const clang::Type *typeObj, bool builtIn)
{
    if (typeObj == NULL)
    {
        FloatingPointTypeInfo info;
        info.isFloatingPoint = false;
        info.isVector = 0;
        info.typeObj = NULL;
        info.isArray = false;
        info.isPointer = false;
        return info;
    }
    FloatingPointTypeInfo info;
    info.isArray = false;
    info.isPointer = false;
    if (const clang::ArrayType *arr = dyn_cast<clang::ArrayType>(typeObj))
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis array type");
        info = DissectFloatingPointType(arr->getElementType().getTypePtrOrNull(), false);
        info.isArray = true;
        return info;
    }
    else if (const clang::PointerType *ptr = dyn_cast<clang::PointerType>(typeObj))
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis pointer type");
        info = DissectFloatingPointType(ptr->getPointeeType().getTypePtrOrNull(), false);
        info.isPointer = true;
        return info;
    }
    else if (const clang::PointerType *ptr = dyn_cast<clang::PointerType>(typeObj->getCanonicalTypeInternal()))
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis pointer type");
        info = DissectFloatingPointType(ptr->getPointeeType().getTypePtrOrNull(), false);
        info.isPointer = false;
        return info;
    }

    //    PRINT_DEBUG_MESSAGE("\t\tinnermost type " << typeObj->getCanonicalTypeInternal().getAsString());
    if (const clang::BuiltinType *bltin = dyn_cast<clang::BuiltinType>(typeObj))
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis builtin type, floating point: " << bltin->isFloatingPoint());
        info.isFloatingPoint = bltin->isFloatingPoint();
        info.isVector = 0;
        info.typeObj = typeObj;
        return info;
    }
    else if (typeObj->isStructureType())
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis struct type");
        // TODO: with floating point built-in vectors and __half
        info.isFloatingPoint = false;
        info.isVector = 0;
        std::string typeStr = typeObj->getCanonicalTypeInternal().getAsString();
        if (typeStr == "struct __half")
        {
            info.isFloatingPoint = true;
            info.isVector = 0;
        }
        else
        {
            size_t pos = typeStr.find("struct float");
            if (pos != std::string::npos)
            {
                info.isFloatingPoint = true;
                info.isVector = typeStr[pos + strlen("struct float")] - '1';
            }
            pos = typeStr.find("struct double");
            if (pos != std::string::npos)
            {
                info.isFloatingPoint = true;
                info.isVector = typeStr[pos + strlen("struct double")] - '1';
            }
        }
        info.typeObj = typeObj;
        return info;
    }
    else
    {
        //        PRINT_DEBUG_MESSAGE("\t\tis another type");
        info.isFloatingPoint = false;
        info.isVector = 0;
        info.typeObj = typeObj;
        info.isArray = false;
        info.isPointer = false;
        return info;
    }
}

void loadRules()
{
    varRules.clear();
    callRules.clear();
    fieldRules.clear();
    returnRules.clear();

    if (!jf.is_object())
    {
        return;
    }

    // global
    if (jf.contains("global") && jf["global"].is_array())
    {
        for (const auto &g : jf["global"])
        {
            if (!g.contains("name") || !g.contains("file") || !g.contains("type"))
                continue;
            VarRule rule;
            rule.location = "globalVar";
            rule.name = g["name"];
            rule.file = g["file"];
            rule.type = g["type"];
            if (g.contains("line"))
                rule.line = jsonToInt(g["line"]);
            if (rule.name == "ret.")
                returnRules.push_back(rule);
            else
                varRules.push_back(rule);
        }
    }

    // local / parameters
    if (jf.contains("local") && jf["local"].is_object())
    {
        for (auto it = jf["local"].begin(); it != jf["local"].end(); ++it)
        {
            string func = it.key();
            const auto &arr = it.value();
            if (!arr.is_array())
                continue;
            for (const auto &v : arr)
            {
                if (!v.contains("name") || !v.contains("file") || !v.contains("type"))
                    continue;
                VarRule rule;
                string name = v["name"];
                bool isParam = v.contains("isParam") && v["isParam"].get<bool>();
                rule.location = isParam ? "parmVar" : "localVar";
                rule.name = name;
                rule.func = func;
                rule.file = v["file"];
                rule.type = v["type"];
                if (v.contains("line"))
                    rule.line = jsonToInt(v["line"]);
                if (name == "ret.")
                    returnRules.push_back(rule);
                else
                    varRules.push_back(rule);
            }
        }
    }

    // calls
    if (jf.contains("calls") && jf["calls"].is_object())
    {
        for (auto it = jf["calls"].begin(); it != jf["calls"].end(); ++it)
        {
            string caller = it.key();
            const auto &arr = it.value();
            if (!arr.is_array())
                continue;
            for (const auto &c : arr)
            {
                if (!c.contains("file") || !c.contains("line") || !c.contains("type"))
                    continue;
                CallRule rule;
                rule.callerFunc = caller;
                rule.file = c["file"];
                rule.targetCallee = c["type"];
                rule.line = jsonToInt(c["line"]);
                if (c.contains("column"))
                    rule.column = jsonToInt(c["column"]);
                callRules.push_back(rule);
            }
        }
    }

    // structs / record fields
    if (jf.contains("structs") && jf["structs"].is_object())
    {
        for (auto it = jf["structs"].begin(); it != jf["structs"].end(); ++it)
        {
            string recordName = it.key();
            const auto &arr = it.value();
            if (!arr.is_array())
                continue;
            for (const auto &m : arr)
            {
                if (!m.contains("member_index") || !m.contains("type"))
                    continue;
                FieldRule rule;
                rule.record = recordName;
                rule.index = m["member_index"].get<int>();
                rule.type = m["type"];
                fieldRules.push_back(rule);
            }
        }
    }
}

static bool hasRelevantRulesForFile(const string &fileName)
{
    string base = basename(fileName);
    for (const auto &rule : varRules)
    {
        if (basename(rule.file) == base)
            return true;
    }
    for (const auto &rule : returnRules)
    {
        if (basename(rule.file) == base)
            return true;
    }
    for (const auto &rule : callRules)
    {
        if (basename(rule.file) == base)
            return true;
    }
    if (!fieldRules.empty())
        return true;
    return false;
}

void transformType(string location, VarDecl *val, ASTContext *astContext)
{
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation loc = val->getLocation();
    if (!loc.isValid() || loc.isMacroID() || !SM.isWrittenInMainFile(SM.getSpellingLoc(loc)))
        return;

    const clang::Type *typeObj = val->getType().getTypePtrOrNull();
    if (typeObj)
    {
        FloatingPointTypeInfo info = DissectFloatingPointType(typeObj, true);

        bool FPStrMatch = false;
        size_t pos1 = val->getType().getAsString().find("double");
        size_t pos2 = val->getType().getAsString().find("float");
        if (pos1 != std::string::npos || pos2 != std::string::npos)
        {
            FPStrMatch = true;
        }

        if (info.isFloatingPoint || FPStrMatch)
        {
            string valueName = val->getNameAsString();
            string typeName = "";
            int line = getLineNumber(astContext, val->getLocation());
            if (location == "parmVar")
                typeName = dyn_cast<clang::ParmVarDecl>(val)->getOriginalType().getAsString();
            else
            {
                typeName = val->getType().getAsString();
                string fileName = getFileName(astContext, val);
                if(fileName.empty()){
                    return ;
                }
                string newTypeName = getNewType(valueName, typeName, funcName, fileName, location, line);
                newTypeName = normalizeNewType(typeName, newTypeName);
                if (newTypeName != "")
                {
                    if (rewriteAllocatorDeclStmtForVar(val, typeName, newTypeName, astContext))
                        return;
                    rewriteAllocatorInitializerForVar(val, typeName, newTypeName, astContext);
                    TypeSourceInfo *TSI = val->getTypeSourceInfo();
                    if (!TSI)
                        return;
                    auto TL = TSI->getTypeLoc();
                    // NOTE: Disabled replacedTypeLocs de-dup here due sporadic
                    // crashes on some LLVM builds. Range text comparison below
                    // still prevents redundant rewrites in most cases.
                    CharSourceRange range;
                    if (val->getType()->isArrayType())
                    {
                        TypeLoc baseLoc = getBaseTypeLoc(TL);
                        if (baseLoc.getBeginLoc().isValid() && baseLoc.getEndLoc().isValid())
                        {
                            string baseNewType = stripArraySuffix(newTypeName);
                            if (typeName.rfind("const ", 0) == 0)
                                baseNewType = stripLeadingConst(baseNewType);
                            range = CharSourceRange::getTokenRange(baseLoc.getBeginLoc(), baseLoc.getEndLoc());
                            string rangeText = getSourceTextPreferRewritten(range, astContext);
                            if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                                return;
                            baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                            rewriter.ReplaceText(range, baseNewType);
                            return;
                        }
                        SourceLocation tsBegin = val->getTypeSpecStartLoc();
                        SourceLocation tsEnd = val->getTypeSpecEndLoc();
                        if (tsBegin.isValid() && tsEnd.isValid())
                        {
                            string baseNewType = stripArraySuffix(newTypeName);
                            if (typeName.rfind("const ", 0) == 0)
                                baseNewType = stripLeadingConst(baseNewType);
                            range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
                            string rangeText = getSourceTextPreferRewritten(range, astContext);
                            if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                                return;
                            baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                            rewriter.ReplaceText(range, baseNewType);
                            return;
                        }
                    }
                    SourceLocation tsBegin = val->getTypeSpecStartLoc();
                    SourceLocation tsEnd = val->getTypeSpecEndLoc();
                    if (tsBegin.isValid() && tsEnd.isValid())
                    {
                        range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
                    }
                    else
                    {
                        range = CharSourceRange::getTokenRange(TL.getBeginLoc(), TL.getEndLoc());
                    }
                    string rangeText = getSourceTextPreferRewritten(range, astContext);
                    if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(newTypeName))
                        return;
                    string replacement = ensureTrailingSpaceIfNeeded(newTypeName, range, astContext);
                    rewriter.ReplaceText(range, replacement);
                    ensureSpaceBeforeIdentifier(val->getLocation(), astContext);
                }
            }
        }
    }
}

void transformSwitch(clang::DeclRefExpr *declSt, clang::FunctionDecl *libcall, ASTContext *astContext)
{
    string valueName = libcall->getNameAsString();
    string switchName = libcall->getNameAsString();
    auto isBuiltinLikeRewriteTarget = [&](const string &name) {
        static const unordered_set<string> allowed = {
            "sqrt", "sqrtf", "sqrtl",
            "exp", "expf", "expl",
            "pow", "powf", "powl",
            "sin", "sinf", "sinl",
            "cos", "cosf", "cosl",
            "tan", "tanf", "tanl",
            "asin", "asinf", "asinl",
            "acos", "acosf", "acosl",
            "atan", "atanf", "atanl",
            "atan2", "atan2f", "atan2l",
            "log", "logf", "logl",
            "log10", "log10f", "log10l",
            "fabs", "fabsf", "fabsl",
            "cbrt", "cbrtf", "cbrtl",
            "hypot", "hypotf", "hypotl",
            "floor", "floorf", "floorl",
            "ceil", "ceilf", "ceill",
            "trunc", "truncf", "truncl",
            "round", "roundf", "roundl"
        };
        return allowed.count(name) > 0;
    };
    string fileName = getFileName(astContext, declSt);
    if(fileName.empty()){
                    return ;
                }
    auto loc = declSt->getLocation();
    int line = getLineNumber(astContext, loc);
    int column = astContext->getSourceManager().getSpellingColumnNumber(loc);
    string newCallName = getNewCallTarget(funcName, fileName, switchName, line, column);
    newCallName = stripHeaderPrefixFromCallName(trimSpaces(newCallName));
    if (newCallName != "")
    {
        string castName = trimSpaces(newCallName);
        if (castName == "float" || castName == "double" || castName == "long double")
        {
            auto parents = astContext->getParents(*declSt);
            for (const auto &parent : parents)
            {
                if (const auto *call = parent.get<CallExpr>())
                {
                    if (call->getCallee()->IgnoreParenImpCasts() != declSt)
                        continue;
                    if (call->getNumArgs() != 1)
                        return;
                    CharSourceRange callRange = CharSourceRange::getTokenRange(call->getSourceRange());
                    CharSourceRange argRange = CharSourceRange::getTokenRange(call->getArg(0)->getSourceRange());
                    string argText = getSourceTextPreferRewritten(argRange, astContext);
                    string replacement = "(" + castName + ")(" + argText + ")";
                    rewriter.ReplaceText(callRange, replacement);
                    return;
                }
            }
            return;
        }
        if (!isBuiltinLikeRewriteTarget(switchName) && !isBuiltinLikeRewriteTarget(castName))
            return;
        rewriter.ReplaceText(loc, valueName.length(), newCallName);
    }
}

bool GlobVisitor::VisitVarDecl(VarDecl *val)
{
    if (val->hasGlobalStorage())
    {
        transformType("globalVar", val, astContext);
    }
    return true;
}

bool FieldVisitor::VisitFieldDecl(FieldDecl *val)
{
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation loc = val->getLocation();
    if (!loc.isValid() || loc.isMacroID() || !SM.isWrittenInMainFile(SM.getSpellingLoc(loc)))
        return true;

    const clang::Type *typeObj = val->getType().getTypePtrOrNull();
    if (typeObj)
    {
        FloatingPointTypeInfo info = DissectFloatingPointType(typeObj, true);

        bool FPStrMatch = false;
        size_t pos1 = val->getType().getAsString().find("double");
        size_t pos2 = val->getType().getAsString().find("float");
        if (pos1 != std::string::npos || pos2 != std::string::npos)
        {
            FPStrMatch = true;
        }

        if (info.isFloatingPoint || FPStrMatch)
        {
            string fieldName = val->getNameAsString();
            string recordName = "";
            if (const RecordDecl *parent = val->getParent())
            {
                recordName = parent->getNameAsString();
            }
            string typeName = val->getType().getAsString();
            string fileName = getFileName(astContext, val);
            if(fileName.empty()){
                return true;
            }
            int fieldIndex = static_cast<int>(val->getFieldIndex());
            string newTypeName = getNewFieldType(fieldName, recordName, fieldIndex, typeName, fileName);
            if (newTypeName != "")
            {
                newTypeName = normalizeNewType(typeName, newTypeName);
                TypeSourceInfo *TSI = val->getTypeSourceInfo();
                if (!TSI)
                    return true;
                auto TL = TSI->getTypeLoc();
                // NOTE: FieldDecl de-dup tracking via replacedTypeLocs was causing
                // sporadic crashes on some TU/LLVM builds. For field rewrites we
                // skip this guard and rely on text-equality checks below.
                CharSourceRange range;
                if (val->getType()->isArrayType())
                {
                    TypeLoc baseLoc = getBaseTypeLoc(TL);
                    if (baseLoc.getBeginLoc().isValid() && baseLoc.getEndLoc().isValid())
                    {
                        string baseNewType = stripArraySuffix(newTypeName);
                        if (typeName.rfind("const ", 0) == 0)
                            baseNewType = stripLeadingConst(baseNewType);
                        range = CharSourceRange::getTokenRange(baseLoc.getBeginLoc(), baseLoc.getEndLoc());
                        string rangeText = getSourceTextPreferRewritten(range, astContext);
                        if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                            return true;
                        baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                        rewriter.ReplaceText(range, baseNewType);
                        return true;
                    }
                    SourceLocation tsBegin = val->getTypeSpecStartLoc();
                    SourceLocation tsEnd = val->getTypeSpecEndLoc();
                    if (tsBegin.isValid() && tsEnd.isValid())
                    {
                        string baseNewType = stripArraySuffix(newTypeName);
                        if (typeName.rfind("const ", 0) == 0)
                            baseNewType = stripLeadingConst(baseNewType);
                        range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
                        string rangeText = getSourceTextPreferRewritten(range, astContext);
                        if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                            return true;
                        baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                        rewriter.ReplaceText(range, baseNewType);
                        return true;
                    }
                }
                SourceLocation tsBegin = val->getTypeSpecStartLoc();
                SourceLocation tsEnd = val->getTypeSpecEndLoc();
                if (tsBegin.isValid() && tsEnd.isValid())
                {
                    range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
                }
                else
                {
                    range = CharSourceRange::getTokenRange(TL.getBeginLoc(), TL.getEndLoc());
                }
                string rangeText = getSourceTextPreferRewritten(range, astContext);
                if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(newTypeName))
                    return true;
                string replacement = ensureTrailingSpaceIfNeeded(newTypeName, range, astContext);
                rewriter.ReplaceText(range, replacement);
                ensureSpaceBeforeIdentifier(val->getLocation(), astContext);
            }
        }
    }
    return true;
}

bool VarsVisitor::VisitVarDecl(VarDecl *val)
{
    auto parents = astContext->getParents(*val);
    for (const auto &parent : parents)
    {
        if (const auto *declSt = parent.get<DeclStmt>())
        {
            if (!declSt->isSingleDecl())
            {
                return true;
            }
        }
    }
    transformType("localVar", val, astContext);
    return true;
}

bool VarsVisitor::VisitDeclStmt(DeclStmt *st)
{
    if (st == nullptr || st->isSingleDecl())
        return true;

    SourceManager &SM = astContext->getSourceManager();
    if (!SM.isWrittenInMainFile(st->getBeginLoc()) || st->getBeginLoc().isMacroID())
        return true;

    vector<VarDecl *> vars;
    for (Decl *decl : st->decls())
    {
        if (VarDecl *var = dyn_cast<VarDecl>(decl))
        {
            if (!var->getNameAsString().empty())
                vars.push_back(var);
        }
    }
    if (vars.size() <= 1)
        return true;

    vector<string> finalTypes;
    vector<string> declTexts;
    for (VarDecl *var : vars)
    {
        string typeName = var->getType().getAsString();
        string fileName = getFileName(astContext, var);
        if (fileName.empty())
            return true;
        int line = getLineNumber(astContext, var->getLocation());
        string newTypeName = getNewType(var->getNameAsString(), typeName, funcName, fileName, "localVar", line);
        newTypeName = normalizeNewType(typeName, newTypeName);
        if (newTypeName.empty())
            newTypeName = typeName;

        string baseType = newTypeName;
        if (baseType.find('[') != string::npos)
            baseType = stripArraySuffix(baseType);
        baseType = preserveConstPrefix(typeName, baseType);

        string storage = "";
        switch (var->getStorageClass())
        {
        case SC_Static:
            storage = "static ";
            break;
        case SC_Extern:
            storage = "extern ";
            break;
        case SC_Register:
            storage = "register ";
            break;
        case SC_Auto:
            storage = "auto ";
            break;
        default:
            break;
        }

        string finalType = storage + baseType;
        finalTypes.push_back(finalType);

    }

    bool hasDifferentType = false;
    if (!finalTypes.empty())
    {
        const string &firstType = finalTypes.front();
        for (size_t i = 1; i < finalTypes.size(); ++i)
        {
            if (finalTypes[i] != firstType)
            {
                hasDifferentType = true;
                break;
            }
        }
    }

    bool needsRewrite = hasDifferentType;
    if (!needsRewrite)
    {
        for (size_t i = 0; i < vars.size(); ++i)
        {
            VarDecl *var = vars[i];
            string typeName = var->getType().getAsString();
            string originalBase = typeName;
            if (originalBase.find('[') != string::npos)
                originalBase = stripArraySuffix(originalBase);
            originalBase = preserveConstPrefix(typeName, originalBase);

            string storage = "";
            switch (var->getStorageClass())
            {
            case SC_Static:
                storage = "static ";
                break;
            case SC_Extern:
                storage = "extern ";
                break;
            case SC_Register:
                storage = "register ";
                break;
            case SC_Auto:
                storage = "auto ";
                break;
            default:
                break;
            }

            string originalType = storage + originalBase;
            if (normalizeTypeForCompare(finalTypes[i]) != normalizeTypeForCompare(originalType))
            {
                needsRewrite = true;
                break;
            }
        }
    }

    if (!needsRewrite)
        return true;

    CharSourceRange stmtRange = CharSourceRange::getTokenRange(st->getSourceRange());
    string stmtText = getSourceTextRaw(stmtRange, astContext);
    size_t semicolon = stmtText.rfind(';');
    if (semicolon != string::npos)
        stmtText = stmtText.substr(0, semicolon);

    vector<string> segments;
    int paren = 0;
    int bracket = 0;
    int brace = 0;
    bool inString = false;
    bool inChar = false;
    bool escape = false;
    bool inLineComment = false;
    bool inBlockComment = false;
    size_t segStart = 0;
    for (size_t i = 0; i < stmtText.size(); ++i)
    {
        char c = stmtText[i];
        if (inLineComment)
        {
            if (c == '\n')
                inLineComment = false;
            continue;
        }
        if (inBlockComment)
        {
            if (c == '*' && i + 1 < stmtText.size() && stmtText[i + 1] == '/')
            {
                inBlockComment = false;
                ++i;
            }
            continue;
        }
        if (escape)
        {
            escape = false;
            continue;
        }
        if (c == '\\')
        {
            escape = true;
            continue;
        }
        if (!inChar && c == '"' )
        {
            inString = !inString;
            continue;
        }
        if (!inString && c == '\'')
        {
            inChar = !inChar;
            continue;
        }
        if (inString || inChar)
            continue;
        if (c == '/' && i + 1 < stmtText.size() && stmtText[i + 1] == '/')
        {
            inLineComment = true;
            ++i;
            continue;
        }
        if (c == '/' && i + 1 < stmtText.size() && stmtText[i + 1] == '*')
        {
            inBlockComment = true;
            ++i;
            continue;
        }
        if (c == '(') paren++;
        else if (c == ')') paren = (paren > 0) ? paren - 1 : 0;
        else if (c == '[') bracket++;
        else if (c == ']') bracket = (bracket > 0) ? bracket - 1 : 0;
        else if (c == '{') brace++;
        else if (c == '}') brace = (brace > 0) ? brace - 1 : 0;
        else if (c == ',' && paren == 0 && bracket == 0 && brace == 0)
        {
            segments.push_back(stmtText.substr(segStart, i - segStart));
            segStart = i + 1;
        }
    }
    segments.push_back(stmtText.substr(segStart));

    if (segments.size() != vars.size())
        return true;

    if (!segments.empty())
    {
        size_t prefixLen = 0;
        string seg0 = segments[0];
        if (!vars.empty())
        {
            SourceLocation stmtBegin = SM.getSpellingLoc(st->getBeginLoc());
            SourceLocation firstVarLoc = SM.getSpellingLoc(vars[0]->getLocation());
            if (stmtBegin.isValid() && firstVarLoc.isValid() &&
                SM.getFileID(stmtBegin) == SM.getFileID(firstVarLoc))
            {
                unsigned beginOff = SM.getFileOffset(stmtBegin);
                unsigned varOff = SM.getFileOffset(firstVarLoc);
                if (varOff >= beginOff)
                    prefixLen = static_cast<size_t>(varOff - beginOff);
            }

            if (prefixLen == 0)
            {
                // Fallback for unusual rewritten text where offset-based slicing is not usable.
                // For multi-declarator statements like
                //   double d[4], dd[4], e[4];
                // keep the first declarator name (`d`) and only strip the type prefix.
                const string firstName = vars[0]->getNameAsString();
                if (!firstName.empty())
                {
                    size_t pos = 0;
                    while ((pos = seg0.find(firstName, pos)) != string::npos)
                    {
                        bool leftOk = (pos == 0) ||
                                      !(isalnum(static_cast<unsigned char>(seg0[pos - 1])) || seg0[pos - 1] == '_');
                        size_t after = pos + firstName.size();
                        bool rightOk = (after >= seg0.size()) ||
                                       !(isalnum(static_cast<unsigned char>(seg0[after])) || seg0[after] == '_');
                        if (leftOk && rightOk)
                        {
                            prefixLen = pos;
                            break;
                        }
                        pos = after;
                    }
                }
            }

            if (prefixLen == 0)
            {
                SourceLocation typeEnd = SM.getSpellingLoc(vars[0]->getTypeSpecEndLoc());
                if (stmtBegin.isValid() && typeEnd.isValid())
                {
                    SourceLocation typeEndTok = Lexer::getLocForEndOfToken(typeEnd, 0, SM, astContext->getLangOpts());
                    unsigned beginOff = SM.getFileOffset(stmtBegin);
                    unsigned endOff = SM.getFileOffset(typeEndTok);
                    if (endOff >= beginOff)
                        prefixLen = static_cast<size_t>(endOff - beginOff);
                }
            }
        }

        if (prefixLen > seg0.size())
            prefixLen = seg0.size();
        segments[0] = segments[0].substr(prefixLen);
    }

    for (size_t i = 0; i < segments.size(); ++i)
    {
        string seg = ltrim(segments[i]);
        if (seg.empty())
            return true;
        declTexts.push_back(seg);
    }

    string indent = "";
    for (char c : stmtText)
    {
        if (c == ' ' || c == '\t')
            indent.push_back(c);
        else
            break;
    }
    string newText;
    for (size_t i = 0; i < vars.size(); ++i)
    {
        if (i == 0)
            newText += indent + finalTypes[i] + " " + declTexts[i] + ";";
        else
            newText += " " + finalTypes[i] + " " + declTexts[i] + ";";
    }

    rewriter.ReplaceText(stmtRange, newText);
    // NOTE: Disabled replacedTypeLocs insert here due instability.
    return true;
}

bool FuncStmtVisitor::VisitStmt(Stmt *st)
{
    //    PrintStatement("Statement: ", st, astContext);
    if (clang::DeclRefExpr *declSt = dyn_cast<clang::DeclRefExpr>(st))
    {
        if (libcall_flag == 0)
        {
            if (clang::VarDecl *var = dyn_cast<clang::VarDecl>(declSt->getDecl()))
            {
                if (var->getNameAsString() == parm_Name)
                {
                    rewriter.InsertText(declSt->getLocation(), parm_Name, true, true);
                }
            }
        }
        else
        {
            if (clang::FunctionDecl *libcall = dyn_cast<clang::FunctionDecl>(declSt->getDecl()))
            {
                transformSwitch(declSt, libcall, astContext);
            }
        }
    }
    return true;
}

bool FuncStmtVisitor::VisitCallExpr(CallExpr *call)
{
    if (libcall_flag == 0)
        return true;
    if (!call)
        return true;
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation callLoc = call->getExprLoc();
    if (!callLoc.isValid() || callLoc.isMacroID() || !SM.isWrittenInMainFile(callLoc))
        return true;
    FunctionDecl *callee = call->getDirectCallee();
    if (!callee)
        return true;
    if (callee->isVariadic())
        return true;
    if (!callee->hasBody())
        return true;
    SourceLocation calleeLoc = callee->getLocation();
    if (!calleeLoc.isValid() || calleeLoc.isMacroID() || !SM.isWrittenInMainFile(calleeLoc))
        return true;
    if (call->getNumArgs() != callee->getNumParams())
        return true;

    vector<string> desiredParamTypes;
    desiredParamTypes.reserve(call->getNumArgs());
    bool mismatch = false;
    bool returnTypeChanged = false;
    string calleeFileName = getFileName(astContext, callee);
    if (!calleeFileName.empty())
    {
        int calleeLine = getLineNumber(astContext, callee->getLocation());
        string oldReturn = callee->getReturnType().getAsString();
        string newReturn = getNewReturnType(callee->getNameAsString(), calleeFileName, oldReturn, calleeLine);
        if (!newReturn.empty() &&
            normalizeTypeForSignature(normalizeNewType(oldReturn, newReturn)) != normalizeTypeForSignature(oldReturn))
        {
            returnTypeChanged = true;
        }
    }
    for (unsigned i = 0; i < call->getNumArgs(); ++i)
    {
        Expr *arg = call->getArg(i);
        string actualType = getExprTypeAfterTransform(arg, astContext, funcName);
        ParmVarDecl *paramDecl = callee->getParamDecl(i);
        string desiredType = getConfiguredParamTypeForCallee(callee, i, astContext);
        string paramType = callee->getParamDecl(i)->getType().getAsString();
        bool hasExplicitCalleeRule = false;
        if (paramDecl)
        {
            string fileName = getFileName(astContext, paramDecl);
            if (!fileName.empty())
            {
                string rawConfiguredType = getConfiguredTypeRaw(paramDecl->getNameAsString(),
                                                                callee->getNameAsString(),
                                                                fileName,
                                                                "parmVar",
                                                                getLineNumber(astContext, paramDecl->getLocation()));
                hasExplicitCalleeRule = !rawConfiguredType.empty();
            }
        }
        // Only fall back to the caller-side transformed type when the callee
        // does not have an explicit parmVar rule. If JSON explicitly fixes a
        // callee parameter type (even if it equals the original signature), we
        // must preserve that callee-side choice and cast at the call site.
        if (desiredType.empty())
        {
            desiredType = actualType;
        }
        else if (!hasExplicitCalleeRule &&
                 normalizeTypeForSignature(desiredType) == normalizeTypeForSignature(paramType) &&
                 normalizeTypeForSignature(actualType) != normalizeTypeForSignature(desiredType))
        {
            desiredType = actualType;
        }
        // If caller and callee disagree on the element type of a floating-point
        // pointer/array, preserving the callee-side type would force an unsafe
        // reinterpret-cast at the call edge. In that case prefer the caller's
        // actual storage type and force a cloned function with a compatible
        // signature.
        if (shouldPreferCallerStorageTypeAtCallEdge(actualType, desiredType))
        {
            desiredType = actualType;
        }
        desiredParamTypes.push_back(desiredType);
        if (normalizeTypeForSignature(paramType) != normalizeTypeForSignature(desiredType))
            mismatch = true;
    }
    if (!mismatch && !returnTypeChanged)
        return true;

    bool isCMainFile = false;
    if (auto mainFile = SM.getFileEntryRefForID(SM.getMainFileID()))
    {
        string mainName = mainFile->getName().str();
        if (mainName.size() >= 2 && mainName.rfind(".c") == mainName.size() - 2)
            isCMainFile = true;
    }

    if (astContext->getLangOpts().CPlusPlus && !isCMainFile)
    {
        if (isa<CXXMethodDecl>(callee))
            return true;
        if (hasMatchingOverload(callee, desiredParamTypes, astContext))
            return true;
        string key = buildOverloadKey(callee, desiredParamTypes, astContext);
        if (insertedOverloadKeys.count(key))
            return true;
        string wrapper = buildWrapperFunction(callee, desiredParamTypes);
        if (wrapper.empty())
            return true;
        insertFunctionPrototype(callee, callee->getNameAsString(), desiredParamTypes, astContext);
        SourceLocation insertLoc = SM.getSpellingLoc(callee->getBeginLoc());
        if (!insertLoc.isValid())
            return true;
        rewriter.InsertText(insertLoc, wrapper, true, true);
        insertedOverloadKeys.insert(key);
        return true;
    }

    string wrapperName = pickClonedFunctionName(callee, desiredParamTypes, astContext);
    if (wrapperName.empty() || callee->getNameAsString() == wrapperName)
        return true;
    if (hasMatchingFunctionByName(callee, wrapperName, desiredParamTypes, astContext))
    {
        if (auto *calleeRef = dyn_cast<DeclRefExpr>(call->getCallee()->IgnoreParenImpCasts()))
        {
            SourceLocation nameLoc = calleeRef->getLocation();
            if (nameLoc.isValid())
                rewriter.ReplaceText(nameLoc, callee->getNameAsString().size(), wrapperName);
        }
        return true;
    }
    string wrapperKey = buildWrapperKeyByName(callee, wrapperName, desiredParamTypes, astContext);
    if (insertedOverloadKeys.count(wrapperKey))
        return true;
    string wrapper = buildClonedFunctionWithName(callee, wrapperName, desiredParamTypes, astContext);
    if (wrapper.empty())
        return true;
    insertFunctionPrototype(callee, wrapperName, desiredParamTypes, astContext);
    SourceLocation insertLoc = Lexer::getLocForEndOfToken(callee->getEndLoc(), 0, SM, astContext->getLangOpts());
    if (!insertLoc.isValid())
        return true;
    rewriter.InsertText(insertLoc, "\n\n" + wrapper, true, true);
    insertedOverloadKeys.insert(wrapperKey);
    insertedFunctionNames.insert(buildFunctionNameKey(callee, wrapperName, astContext));

    if (auto *calleeRef = dyn_cast<DeclRefExpr>(call->getCallee()->IgnoreParenImpCasts()))
    {
        SourceLocation nameLoc = calleeRef->getLocation();
        if (nameLoc.isValid())
            rewriter.ReplaceText(nameLoc, callee->getNameAsString().size(), wrapperName);
    }

    for (unsigned i = 0; i < call->getNumArgs(); ++i)
    {
        Expr *arg = call->getArg(i);
        string actualType = getExprTypeAfterTransform(arg, astContext, funcName);
        string desiredType = desiredParamTypes[i];
        if (normalizeTypeForSignature(actualType) == normalizeTypeForSignature(desiredType))
            continue;
        CharSourceRange argRange = CharSourceRange::getTokenRange(arg->getSourceRange());
        string argText = getSourceTextPreferRewritten(argRange, astContext);
        if (argText.empty())
            continue;
        string casted = "(" + desiredType + ")(" + argText + ")";
        rewriter.ReplaceText(argRange, casted);
    }
    return true;
}

bool FuncVisitor::VisitFunctionDecl(FunctionDecl *func)
{
    SourceManager &SM = astContext->getSourceManager();
    SourceLocation loc = func->getLocation();
    if (!loc.isValid() || loc.isMacroID() || !SM.isWrittenInMainFile(SM.getSpellingLoc(loc)))
        return true;

    funcName = func->getNameInfo().getName().getAsString();
    bool hasBody = func->doesThisDeclarationHaveABody();
    bool preserveOriginalSignature = hasBody && !func->isMain();
    bool signatureNeedsClone = false;
    bool paramTypesChanged = false;
    string originalFunctionText;
    CharSourceRange functionRange;
    if (preserveOriginalSignature)
    {
        functionRange = CharSourceRange::getTokenRange(func->getSourceRange());
        originalFunctionText = getSourceTextRaw(functionRange, astContext);
        string fileName = getFileName(astContext, func);
        if (!fileName.empty())
        {
            int line = hasBody ? getLineNumber(astContext, func->getLocation()) : -1;
            string returnType = func->getReturnType().getAsString();
            string newReturnType = getNewReturnType(funcName, fileName, returnType, line);
            newReturnType = normalizeNewType(returnType, newReturnType);
            if (!newReturnType.empty() &&
                normalizeTypeForCompare(newReturnType) != normalizeTypeForCompare(returnType))
            {
                signatureNeedsClone = true;
            }
            for (ParmVarDecl *param : func->parameters())
            {
                string valueName = param->getNameAsString();
                string typeName = param->getOriginalType().getAsString();
                string paramFileName = getFileName(astContext, param);
                if (paramFileName.empty())
                    continue;
                int paramLine = getLineNumber(astContext, param->getLocation());
                string newTypeName = getNewType(valueName, typeName, funcName, paramFileName, "parmVar", paramLine);
                newTypeName = stripTrailingParamName(normalizeNewType(typeName, newTypeName), valueName);
                if (!newTypeName.empty() &&
                    normalizeTypeForCompare(newTypeName) != normalizeTypeForCompare(typeName))
                {
                    signatureNeedsClone = true;
                    break;
                }
            }
        }
    }

    if (!preserveOriginalSignature)
    {
        string fileName = getFileName(astContext, func);
        if (!fileName.empty())
        {
            int line = hasBody ? getLineNumber(astContext, func->getLocation()) : -1;
            string returnType = func->getReturnType().getAsString();
            string newReturnType = getNewReturnType(funcName, fileName, returnType, line);
            newReturnType = normalizeNewType(returnType, newReturnType);
            if (!newReturnType.empty())
            {
                SourceRange retRange = func->getReturnTypeSourceRange();
                if (retRange.isValid())
                {
                    CharSourceRange retCharRange = CharSourceRange::getTokenRange(retRange);
                    string replacement = ensureTrailingSpaceIfNeeded(newReturnType, retCharRange, astContext);
                    rewriter.ReplaceText(retCharRange, replacement);
                }
            }
        }
    }

    if (!preserveOriginalSignature)
    {
        for (ParmVarDecl *param : func->parameters())
        {
            string valueName = param->getNameAsString();
            string typeName = param->getOriginalType().getAsString();
            string fileName = getFileName(astContext, param);
            if (fileName.empty())
                continue;
            int line = hasBody ? getLineNumber(astContext, param->getLocation()) : -1;
            string newTypeName = getNewType(valueName, typeName, funcName, fileName, "parmVar", line);
            newTypeName = stripTrailingParamName(normalizeNewType(typeName, newTypeName), valueName);
            if (newTypeName.empty())
                continue;
            TypeSourceInfo *TSI = param->getTypeSourceInfo();
            if (!TSI)
                continue;
            auto TL = TSI->getTypeLoc();
            CharSourceRange range;
            if (param->getType()->isArrayType())
            {
                TypeLoc baseLoc = getBaseTypeLoc(TL);
                if (baseLoc.getBeginLoc().isValid() && baseLoc.getEndLoc().isValid())
                {
                    string baseNewType = stripArraySuffix(newTypeName);
                    if (typeName.rfind("const ", 0) == 0)
                        baseNewType = stripLeadingConst(baseNewType);
                    range = CharSourceRange::getTokenRange(baseLoc.getBeginLoc(), baseLoc.getEndLoc());
                    string rangeText = getSourceTextPreferRewritten(range, astContext);
                    if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                        continue;
                    baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                    rewriter.ReplaceText(range, baseNewType);
                    continue;
                }
                SourceLocation tsBegin = param->getTypeSpecStartLoc();
                SourceLocation tsEnd = param->getTypeSpecEndLoc();
                if (tsBegin.isValid() && tsEnd.isValid())
                {
                    string baseNewType = stripArraySuffix(newTypeName);
                    if (typeName.rfind("const ", 0) == 0)
                        baseNewType = stripLeadingConst(baseNewType);
                    range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
                    string rangeText = getSourceTextPreferRewritten(range, astContext);
                    if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(baseNewType))
                        continue;
                    baseNewType = ensureTrailingSpaceIfNeeded(baseNewType, range, astContext);
                    rewriter.ReplaceText(range, baseNewType);
                    continue;
                }
            }
            SourceLocation tsBegin = param->getTypeSpecStartLoc();
            SourceLocation tsEnd = param->getTypeSpecEndLoc();
            if (tsBegin.isValid() && tsEnd.isValid())
            {
                range = CharSourceRange::getTokenRange(tsBegin, tsEnd);
            }
            else
            {
                range = CharSourceRange::getTokenRange(TL.getBeginLoc(), TL.getEndLoc());
            }
            string rangeText = getSourceTextPreferRewritten(range, astContext);
            if (normalizeTypeForCompare(rangeText) == normalizeTypeForCompare(newTypeName))
                continue;
            string replacement = ensureParamNameInReplacement(newTypeName, valueName, rangeText);
            replacement = ensureTrailingSpaceIfNeeded(replacement, range, astContext);
            rewriter.ReplaceText(range, replacement);
            ensureSpaceBeforeIdentifier(param->getLocation(), astContext);
            paramTypesChanged = true;
        }
    }

    if (!hasBody)
        return true;

    libcall_flag = 0;
    for (ParmVarDecl *param : func->parameters())
    {
        const clang::Type *typeObj = param->getType().getTypePtrOrNull();
        if (typeObj)
        {
            FloatingPointTypeInfo info = DissectFloatingPointType(typeObj, true);
            if (info.isFloatingPoint)
            {
                if (paramTypesChanged || preserveOriginalSignature)
                    continue;
                string valueName = param->getNameAsString();
                string typeName = dyn_cast<clang::ParmVarDecl>(param)->getOriginalType().getAsString();
                string fileName = getFileName(astContext, param);
                if(fileName.empty()){
                    return true;
                }
                int line = getLineNumber(astContext, param->getLocation());
                string newTypeName = getNewType(valueName, typeName, funcName, fileName, "parmVar", line);
                //                if (1) {
                if (newTypeName != "")
                {
                    parm_Name = valueName;
                    type_Name = typeName;
                    new_TypeName = stripTrailingParamName(normalizeNewType(typeName, newTypeName), valueName);

                    SourceLocation ST = func->getBody()->getSourceRange().getBegin().getLocWithOffset(1);
                    string tobeinsert = "";
                    if (type_Name.back() == ']' || type_Name.back() == '*')
                    {
                        int count1 = countSubString(type_Name, "]");
                        int count2 = countSubString(type_Name, "*");
                        int ptrLevel = (count2 > 0) ? count2 : count1;
                        string baseNewType = stripPointerSuffix(stripArraySuffix(new_TypeName));
                        baseNewType = stripLeadingConst(baseNewType);
                        string stars(ptrLevel, '*');
                        tobeinsert = "\n  " + baseNewType + " " + stars + " " + parm_Name + parm_Name +
                                     " = (" + baseNewType + " " + stars + ")" + parm_Name + ";\n";
                    }
                    else
                    {
                        tobeinsert = "\n  " + new_TypeName + " " + parm_Name + parm_Name + " = " + parm_Name + ";\n";
                    }
                    rewriter.InsertText(ST, tobeinsert, true, true);

                    st_visitor->TraverseStmt(func->getBody());
                }
            }
        }
    }
    libcall_flag = 1;
    // Clone-rewrite must also see call sites in main(); otherwise a mixed
    // object allocated in main can still call the original function
    // signature and leave argument/parameter types inconsistent.
    st_visitor->TraverseStmt(func->getBody());
    vars_visitor->TraverseStmt(func->getBody());

    if (preserveOriginalSignature && signatureNeedsClone && !originalFunctionText.empty())
    {
        CharSourceRange bodyRange = CharSourceRange::getTokenRange(func->getBody()->getSourceRange());
        string functionKey = buildFunctionNameKey(func, funcName, astContext);
        string bodyKey = buildFunctionNameKey(func, funcName, astContext) + ":body";
        string rewrittenFunctionText = rewriter.getRewrittenText(functionRange.getAsRange());
        string rewrittenBody = getSourceTextPreferRewritten(bodyRange, astContext);
        if (!rewrittenFunctionText.empty())
            preservedFunctionTexts[functionKey] = rewrittenFunctionText;
        if (!rewrittenBody.empty())
            preservedFunctionBodies[bodyKey] = rewrittenBody;
        rewriter.ReplaceText(functionRange, originalFunctionText);
    }

    return true;
}

void TransTypeConsumer::HandleTranslationUnit(ASTContext &Context)
{
    replacedTypeLocs.clear();
    insertedOverloadKeys.clear();
    insertedFunctionNames.clear();
    insertedFunctionDecls.clear();
    preservedFunctionBodies.clear();
    preservedFunctionTexts.clear();
    prototypeInsertLocReady = false;
    FileID id = rewriter.getSourceMgr().getMainFileID();
    string basefilename = basename(rewriter.getSourceMgr().getFilename(rewriter.getSourceMgr().getLocForStartOfFile(id)).str());
    if(basefilename.empty()){
        return ;
    }
    // Normalize output path to end with '/'
    if (!OUTPUT_PATH.empty() && OUTPUT_PATH.back() != '/')
    {
        OUTPUT_PATH += "/";
    }
    string configBase = stripExtension(basename(INPUT_CONFIG));
    string srcExt = "";
    size_t dot = basefilename.rfind('.');
    if (dot != string::npos)
    {
        srcExt = basefilename.substr(dot);
    }
    else
    {
        srcExt = ".c";
    }
    string filename = OUTPUT_PATH + configBase + srcExt;
    //    PRINT_DEBUG_MESSAGE(filename);
    std::ifstream ifs(INPUT_CONFIG);
    jf = nlohmann::json::parse(ifs, nullptr, false);
    if (jf.is_discarded())
    {
        PRINT_DEBUG_MESSAGE("Failed to parse config json.");
        return;
    }
    loadRules();

    // Struct/record field rewriting is opt-in because some historical inputs crashed.
    if (ENABLE_FIELD_CHANGE && !fieldRules.empty())
    {
        field_visitor->TraverseDecl(Context.getTranslationUnitDecl());
    }
    glob_visitor->TraverseDecl(Context.getTranslationUnitDecl());
    func_visitor->TraverseDecl(Context.getTranslationUnitDecl());

    // Create an output file to write the updated code
    std::error_code OutErrorInfo;
    std::error_code ok;
    const RewriteBuffer *RewriteBuf = rewriter.getRewriteBufferFor(id);
    const SourceManager &SM = rewriter.getSourceMgr();
    llvm::StringRef original = SM.getBufferData(id);
    bool hasChanges = false;
    bool hasRelevantRules = hasRelevantRulesForFile(basefilename);
    if (RewriteBuf)
    {
        std::string rewritten(RewriteBuf->begin(), RewriteBuf->end());
        hasChanges = (rewritten != original);
    }
    if (!ENABLE_CHANGE && !hasChanges && !hasRelevantRules)
    {
        PRINT_DEBUG_MESSAGE("No changes detected; skipping output.");
        return;
    }
    if (RewriteBuf)
    {
        llvm::raw_fd_ostream outFile(llvm::StringRef(filename),
                                     OutErrorInfo, llvm::sys::fs::OF_None);
        if (OutErrorInfo == ok)
        {
            outFile << std::string(RewriteBuf->begin(), RewriteBuf->end());
            PRINT_DEBUG_MESSAGE("Output file created - " << filename);
        }
        else
        {
            PRINT_DEBUG_MESSAGE("Could not create file - " << filename);
        }
    }
    else
    {
        llvm::raw_fd_ostream outFile(llvm::StringRef(filename),
                                     OutErrorInfo, llvm::sys::fs::OF_None);
        if (OutErrorInfo == ok)
        {
            outFile << original;
            PRINT_DEBUG_MESSAGE("Output file created (no rewrite buffer) - " << filename);
        }
        else
        {
            PRINT_DEBUG_MESSAGE("Could not create file - " << filename);
        }
    }
}

unique_ptr<ASTConsumer> TransTypeAction::CreateASTConsumer(CompilerInstance &CI, StringRef file)
{
    return make_unique<TransTypeConsumer>(&CI);
}

bool TransTypeAction::ParseArgs(const clang::CompilerInstance &CI,
                                const std::vector<std::string> &args)
{
    // To be written...
    llvm::errs() << "Plugin arg size = " << args.size() << "\n";
    for (unsigned i = 0, e = args.size(); i != e; ++i)
    {
        // Usage: --enable-change=0|1|true|false (default: disabled; when enabled, output even if no changes)
        if (args[i].rfind("--enable-change=", 0) == 0)
        {
            string value = args[i].substr(strlen("--enable-change="));
            bool parsed = false;
            if (parseBoolFlagValue(value, parsed))
                ENABLE_CHANGE = parsed;
            else
                PRINT_DEBUG_MESSAGE("Invalid --enable-change value: " << value);
            llvm::errs() << "Enable change = " << (ENABLE_CHANGE ? "true" : "false") << "\n";
            continue;
        }
        // Usage: --enable-field-change=0|1|true|false (default: disabled)
        if (args[i].rfind("--enable-field-change=", 0) == 0)
        {
            string value = args[i].substr(strlen("--enable-field-change="));
            bool parsed = false;
            if (parseBoolFlagValue(value, parsed))
                ENABLE_FIELD_CHANGE = parsed;
            else
                PRINT_DEBUG_MESSAGE("Invalid --enable-field-change value: " << value);
            llvm::errs() << "Enable field change = " << (ENABLE_FIELD_CHANGE ? "true" : "false") << "\n";
            continue;
        }
        if (args[i] == "--enable-change" || args[i] == "-enable-change")
        {
            if (i + 1 < e)
            {
                bool parsed = false;
                if (parseBoolFlagValue(args[i + 1], parsed))
                    ENABLE_CHANGE = parsed;
                else
                    PRINT_DEBUG_MESSAGE("Invalid --enable-change value: " << args[i + 1]);
                llvm::errs() << "Enable change = " << (ENABLE_CHANGE ? "true" : "false") << "\n";
            }
            else
            {
                PRINT_DEBUG_MESSAGE("Missing value for --enable-change");
            }
            continue;
        }
        if (args[i] == "--enable-field-change" || args[i] == "-enable-field-change")
        {
            if (i + 1 < e)
            {
                bool parsed = false;
                if (parseBoolFlagValue(args[i + 1], parsed))
                    ENABLE_FIELD_CHANGE = parsed;
                else
                    PRINT_DEBUG_MESSAGE("Invalid --enable-field-change value: " << args[i + 1]);
                llvm::errs() << "Enable field change = " << (ENABLE_FIELD_CHANGE ? "true" : "false") << "\n";
            }
            else
            {
                PRINT_DEBUG_MESSAGE("Missing value for --enable-field-change");
            }
            continue;
        }
        if (args[i] == "-output-path")
        {
            if (i + 1 < e)
                OUTPUT_PATH = args[i + 1]; // ./temp-NPB3.3-SER-C/CG/
            else
                PRINT_DEBUG_MESSAGE("Missing output path! Could not generate output file.");
            llvm::errs() << "Output path = " << OUTPUT_PATH << "\n";
        }
        if (args[i] == "-input-config")
        {
            if (i + 1 < e)
                INPUT_CONFIG = args[i + 1]; // config_temp.json
            else
                PRINT_DEBUG_MESSAGE("Missing input config! Could not generate output file.");
            llvm::errs() << "Input config  = " << INPUT_CONFIG << "\n";
        }
    }
    return true;
}

static clang::FrontendPluginRegistry::Add<TransTypeAction>
    X("trans-type", "transform all floating point variables' type from double to float");
