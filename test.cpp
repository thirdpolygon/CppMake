#include <iostream>
#include <string>
#include <iomanip>
#include <clang-c/Index.h>	// This is libclang.

CXChildVisitResult visitor(CXCursor c, CXCursor parent, CXClientData client_data);

int main(void)
{
	const char *args[] = {"-I/usr/lib/llvm-18/include", "-L/usr/lib/llvm-18/lib", "-lclang"};
	CXIndex index = clang_createIndex(0, 1);
	CXTranslationUnit unit = clang_parseTranslationUnit(
		index,
		"header.hpp", args, 3,
		nullptr, 0,
		CXTranslationUnit_None);
	if (unit == nullptr)
	{
		std::cerr << "Unable to parse translation unit. Quitting." << std::endl;
		exit(-1);
	}

		CXCursor cursor = clang_getTranslationUnitCursor(unit);

		int depth = 0;
		clang_visitChildren(cursor, visitor, &depth);

	clang_disposeTranslationUnit(unit);
	clang_disposeIndex(index);
}

CXChildVisitResult visitor(CXCursor c, CXCursor parent, CXClientData client_data)
{
	switch (clang_getCursorKind(c)) {
		case CXCursor_Namespace:
		case CXCursor_ClassDecl:
		case CXCursor_StructDecl:
		case CXCursor_UnionDecl:
		case CXCursor_EnumDecl:
		case CXCursor_EnumConstantDecl:

		case CXCursor_CXXBaseSpecifier:
		case CXCursor_CXXAccessSpecifier:
		case CXCursor_UsingDeclaration:

		case CXCursor_ClassTemplate:
		case CXCursor_ClassTemplatePartialSpecialization:
		case CXCursor_FunctionTemplate:
		case CXCursor_TypeAliasTemplateDecl:
		case CXCursor_TemplateTypeParameter:
		case CXCursor_NonTypeTemplateParameter:
		case CXCursor_TemplateTemplateParameter:

		case CXCursor_FieldDecl:
		case CXCursor_VarDecl:
		case CXCursor_CXXMethod:
		case CXCursor_FunctionDecl:
		case CXCursor_Constructor:
		case CXCursor_Destructor:
		case CXCursor_ConversionFunction:
		case CXCursor_ParmDecl:

		case CXCursor_TypedefDecl:
		case CXCursor_TypeAliasDecl:
		case CXCursor_AnnotateAttr:
		case CXCursor_FriendDecl:
		default:
			std::string kind = std::string(*reinterpret_cast<int*>(client_data) * 4, ' ')
				+ clang_getCString(clang_getCursorKindSpelling(clang_getCursorKind(c)))
				+ std::string("(") + std::to_string(clang_getCursorKind(c))
				+ std::string(")");
		

			std::cout << std::left << std::setw(45) << kind
				<< "'" <<clang_getCString(clang_getCursorSpelling(c)) << "'\n";
			int next_depth = (*reinterpret_cast<int*>(client_data)) + 1;
			clang_visitChildren(c, visitor, &next_depth);
			break;
	}

	return CXChildVisit_Continue;
}
