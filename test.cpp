#include "clang-c/CXString.h"
#include "clang-c/Index.h"
#include <iostream>
#include <string>
#include <iomanip>
#include "test.h"


struct ClientData{
	int depth;
	std::string parentname;
	enum CXCursorKind parentkind; 
};

int main(void)
{
	const char *args[] = {"-I/usr/lib/llvm-18/include", "-L/usr/lib/llvm-18/lib", "-lclang"};
	CXIndex index = clang_createIndex(0, 1);
	CXTranslationUnit unit = clang_parseTranslationUnit(
		index,
		"header.hpp", args, 3,
		nullptr, 0,
		CXTranslationUnit_SkipFunctionBodies);
	if (unit == nullptr)
	{
		std::cerr << "Unable to parse translation unit. Quitting." << std::endl;
		exit(-1);
	}

		CXCursor cursor = clang_getTranslationUnitCursor(unit);

		struct ClientData cdata{0, ""};
		clang_visitChildren(cursor, ::thpg::cppmake::parse::visitor, &cdata);

	clang_disposeTranslationUnit(unit);
	clang_disposeIndex(index);
}

#define COUTLEFT std::cout << std::left << std::setw(45)
#define IOUT COUTLEFT << indent  // Indented cOUT
#define ISOUT(TITLE, CONTENT) IOUT + "  " #TITLE << "'" << CONTENT << "'\n"; // Indented String cOUT
#define INOUT(TITLE, CONTENT) IOUT + "  " #TITLE << CONTENT << "\n";  // Indented Number cOUT

namespace thpg::cppmake::parse {
namespace {
	bool has_default_argument(CXCursor c)
	{
		CXTranslationUnit tu = clang_Cursor_getTranslationUnit(c);
		if (tu == nullptr)
			return false;

		CXToken* tokens = nullptr;
		unsigned int num_tokens = 0;
		clang_tokenize(tu, clang_getCursorExtent(c), &tokens, &num_tokens);

		bool found = false;
		for (unsigned int i = 0; i < num_tokens && !found; ++i) {
			if (clang_getTokenKind(tokens[i]) != CXToken_Punctuation)
				continue;

			CXString spelling = clang_getTokenSpelling(tu, tokens[i]);
			const char* text = clang_getCString(spelling);
			if (text != nullptr && std::string(text) == "=")
				found = true;
			clang_disposeString(spelling);
		}

		if (num_tokens > 0)
			clang_disposeTokens(tu, tokens, num_tokens);
		return found;
	}

	CXChildVisitResult annotation_visitor(CXCursor c, CXCursor /*parent*/, CXClientData client_data)
	{
		if (clang_getCursorKind(c) != CXCursor_AnnotateAttr)
			return CXChildVisit_Continue;

		struct ClientData data = *reinterpret_cast<struct ClientData*>(client_data);
		std::string indent = std::string(data.depth * 4, ' ');
		CXString spelling = clang_getCursorSpelling(c);
		ISOUT(annotation, clang_getCString(spelling))
		clang_disposeString(spelling);
		return CXChildVisit_Continue;
	}

	void visit_annotations(CXCursor c, struct ClientData& data)
	{
		clang_visitChildren(c, annotation_visitor, &data);
	}
}

CXChildVisitResult visitor(CXCursor c, CXCursor parent, CXClientData client_data)
{
	if (clang_Location_isInSystemHeader(clang_getCursorLocation(c)) != 0)
		return CXChildVisit_Continue;

	CXCursorKind cursor_kind = clang_getCursorKind(c);
	if (cursor_kind >= CXCursor_FirstAttr && cursor_kind <= CXCursor_LastAttr)
		return CXChildVisit_Continue;

	struct ClientData next_data = *reinterpret_cast<struct ClientData*>(client_data);
	next_data.depth += 1;

	std::string indent = std::string(
		reinterpret_cast<struct ClientData*>(client_data)->depth * 4, ' ');
	
	next_data.parentkind = clang_getCursorKind(c);
	CXString npkindspelling = clang_getCursorKindSpelling(next_data.parentkind);
	std::string kind = indent
		+ clang_getCString(npkindspelling)
		+ std::string("(") + std::to_string(next_data.parentkind)
		+ std::string(")");
	clang_disposeString(npkindspelling);
	// I'm AntiPlumber because every libclang manually managed object isn't disposed
	// and just goes straight into function params, so everything leaking
	//
	// so i gotta fix it and under this comment line.
	// i fixed above this line or it doesn't have problems,
	// but under this line, i wrote it while my brain was off
	// and i didn't check it
	//
	// waaaahoooo! it's-a me! ANTIMario! I Will Make Every Memory Leak AND I WILL ENJOY IT
		COUTLEFT << kind
			<< "'" << clang_getCString(clang_getCursorSpelling(c)) << "'\n";

	bool recurse = true;
	switch (clang_getCursorKind(c)) {
		case CXCursor_Namespace: {
			// anonymous namespace skip
			unsigned int is_anonymous = clang_Cursor_isAnonymous(c);
			INOUT(is anonymous, is_anonymous)
			if (is_anonymous == 1) {
				INOUT(skipped, "skipped");
				return CXChildVisit_Continue;
			}

			INOUT(is inline, clang_Cursor_isInlineNamespace(c))

			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			break;
		}
		case CXCursor_StructDecl:
		case CXCursor_UnionDecl:
		case CXCursor_ClassDecl: {
			unsigned int is_def = clang_isCursorDefinition(c);
			INOUT(is def, is_def)
			if (is_def == 0) {
				INOUT(skipped, "skipped");
				return CXChildVisit_Continue;
			}
			const char* record_kind = "c";
			switch (clang_getCursorKind(c)) {
				case CXCursor_StructDecl: record_kind = "s"; break;
				case CXCursor_UnionDecl: record_kind = "u"; break;
				default: break;
			}
			INOUT(suc?, record_kind)
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			unsigned int is_anonymous = clang_Cursor_isAnonymous(c);
			INOUT(is anonymous, is_anonymous)
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			if (is_anonymous == 0) {
				next_data.parentname += std::string("::") + canonicalname;
				ISOUT(full name, next_data.parentname)
			} else {
				INOUT(flattened, "anonymous record members use enclosing scope")
			}
			INOUT(is abstract, clang_CXXRecord_isAbstract(c))
			CXType classtype = clang_getCursorType(c);
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(classtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(classtype))))
			INOUT(sizeof, clang_Type_getSizeOf(classtype))
			INOUT(alignof, clang_Type_getAlignOf(classtype))
			visit_annotations(c, next_data);
			break;
		}

		case CXCursor_CXXBaseSpecifier: {
			CXType basetype = clang_getCursorType(c);
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(basetype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(basetype))))
			INOUT(is virtual base, clang_isVirtualBase(c))
			INOUT(CXXAccessSpecifier, clang_getCXXAccessSpecifier(c))
			ISOUT(parentname, next_data.parentname)
			recurse = false;
			break;
		}
		case CXCursor_CXXAccessSpecifier:     //dont use
		case CXCursor_UsingDeclaration:       //dont use
			INOUT(skipped, "skipped");
			return CXChildVisit_Continue;

		case CXCursor_EnumDecl: {
			unsigned int is_def = clang_isCursorDefinition(c);
			INOUT(is def, is_def)
			if (is_def == 0) {
				INOUT(skipped, "skipped");
				return CXChildVisit_Continue;
			}
			unsigned int is_anonymous = clang_Cursor_isAnonymous(c);
			INOUT(is anonymous, is_anonymous)
			INOUT(is scoped, clang_EnumDecl_isScoped(c))
			CXType enumtype = clang_getEnumDeclIntegerType(c);
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			if (is_anonymous == 0) {
				next_data.parentname += std::string("::") + canonicalname;
				ISOUT(full name, next_data.parentname)
			} else {
				INOUT(flattened, "anonymous enum constants use enclosing scope")
			}
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(enumtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(enumtype))))
			INOUT(sizeof, clang_Type_getSizeOf(enumtype))
			INOUT(alignof, clang_Type_getAlignOf(enumtype))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			break;
		}
		case CXCursor_EnumConstantDecl: {
			CXString cursorspelling = clang_getCursorSpelling(c);
			std::string name = clang_getCString(cursorspelling);
			clang_disposeString(cursorspelling);
			ISOUT(name, name);
			std::string fullname = next_data.parentname + std::string("::") + name;
			ISOUT(full name, fullname)
			long long val
				= clang_getEnumConstantDeclValue(c);
			INOUT(val, val)
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}

		case CXCursor_ClassTemplate:
		case CXCursor_ClassTemplatePartialSpecialization:
		case CXCursor_FunctionTemplate:
		case CXCursor_TypeAliasTemplateDecl:
		case CXCursor_TemplateTypeParameter:
		case CXCursor_NonTypeTemplateParameter:
		case CXCursor_TemplateTemplateParameter:
			INOUT(skipped, "template skipped");
			return CXChildVisit_Continue;
 
		case CXCursor_FieldDecl: {
			CXType fieldtype = clang_getCursorType(c);
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(fieldtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(fieldtype))))
			INOUT(is mutable, clang_CXXField_isMutable(c))
			unsigned int is_bitfield = clang_Cursor_isBitField(c);
			INOUT(is bitfield, is_bitfield)
			long long bitoffset = clang_Cursor_getOffsetOfField(c);
			INOUT(offset(bit), bitoffset)
			INOUT(offset(byte), bitoffset / 8)
			if (is_bitfield == 1)
				INOUT(width(bit), clang_getFieldDeclBitWidth(c))
			INOUT(sizeof, clang_Type_getSizeOf(fieldtype))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}

		case CXCursor_VarDecl: {
			CXType vartype = clang_getCursorType(c);
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(vartype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(vartype))))
			INOUT(sizeof, clang_Type_getSizeOf(vartype))
			ISOUT(storage class, clang_Cursor_getStorageClass(c))
			INOUT(is const, clang_isConstQualifiedType(clang_getCursorType(c)))
			INOUT(CXXAccessSpecifier, clang_getCXXAccessSpecifier(c))
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}
		case CXCursor_CXXMethod: {
			INOUT(ArgC, clang_Cursor_getNumArguments(c))
			CXType returntype = clang_getCursorResultType(c);
			CXType methodtype = clang_getCursorType(c);
			ISOUT(return typename, clang_getCString(clang_getTypeSpelling(returntype)))
			ISOUT(return canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(returntype))))
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(methodtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(methodtype))))
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			INOUT(is operator, (canonicalname.rfind("operator", 0) == 0))
			INOUT(is variadic, clang_Cursor_isVariadic(c))
			ISOUT(spec type, clang_getExceptionSpecificationType(methodtype))
			INOUT(ref qualifier, clang_Type_getCXXRefQualifier(methodtype))
			INOUT(is static, clang_CXXMethod_isStatic(c))
			INOUT(is virtual, clang_CXXMethod_isVirtual(c))
			INOUT(is pure virtual, clang_CXXMethod_isPureVirtual(c))
			INOUT(is const, clang_CXXMethod_isConst(c))
			INOUT(is copy op, clang_CXXMethod_isCopyAssignmentOperator(c))
			INOUT(is move op, clang_CXXMethod_isMoveAssignmentOperator(c))
			INOUT(is deleted, clang_CXXMethod_isDeleted(c))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			break;
		}
		case CXCursor_FunctionDecl: {
			INOUT(ArgC, clang_Cursor_getNumArguments(c))
			CXType returntype = clang_getCursorResultType(c);
			CXType methodtype = clang_getCursorType(c);
			ISOUT(return typename, clang_getCString(clang_getTypeSpelling(returntype)))
			ISOUT(return canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(returntype))))
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(methodtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(methodtype))))
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			INOUT(is variadic, clang_Cursor_isVariadic(c))
			ISOUT(spec type, clang_getExceptionSpecificationType(methodtype))
			visit_annotations(c, next_data);
			break;
		}
		case CXCursor_Constructor: {
			INOUT(ArgC, clang_Cursor_getNumArguments(c))
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			CXType ctortype = clang_getCursorType(c);
			ISOUT(spec type, clang_getExceptionSpecificationType(ctortype))
			INOUT(is explicit, clang_CXXMethod_isExplicit(c))
			INOUT(is variadic, clang_Cursor_isVariadic(c))
			INOUT(is deleted, clang_CXXMethod_isDeleted(c))
			INOUT(is default ctor, clang_CXXConstructor_isDefaultConstructor(c))
			INOUT(is copy ctor, clang_CXXConstructor_isCopyConstructor(c))
			INOUT(is move ctor, clang_CXXConstructor_isMoveConstructor(c))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			break;
		}
		case CXCursor_Destructor: {
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			CXType dtortype = clang_getCursorType(c);
			ISOUT(spec type, clang_getExceptionSpecificationType(dtortype))
			INOUT(is virtual, clang_CXXMethod_isVirtual(c))
			INOUT(is pure virtual, clang_CXXMethod_isPureVirtual(c))
			INOUT(is deleted, clang_CXXMethod_isDeleted(c))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}
		case CXCursor_ConversionFunction: {
			CXType returntype = clang_getCursorResultType(c);
			CXType methodtype = clang_getCursorType(c);
			ISOUT(return typename, clang_getCString(clang_getTypeSpelling(returntype)))
			ISOUT(return canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(returntype))))
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(methodtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(methodtype))))
			std::string canonicalname = clang_getCString(
					clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			next_data.parentname += std::string("::") + canonicalname;
			ISOUT(full name, next_data.parentname)
			ISOUT(spec type, clang_getExceptionSpecificationType(methodtype))
			INOUT(ref qualifier, clang_Type_getCXXRefQualifier(methodtype))
			INOUT(is virtual, clang_CXXMethod_isVirtual(c))
			INOUT(is pure virtual, clang_CXXMethod_isPureVirtual(c))
			INOUT(is const, clang_CXXMethod_isConst(c))
			INOUT(is explicit, clang_CXXMethod_isExplicit(c))
			INOUT(is deleted, clang_CXXMethod_isDeleted(c))
			INOUT(CXXAccessSpecifier, [&](){switch (clang_getCXXAccessSpecifier(c)) {
				case CX_CXXInvalidAccessSpecifier:
					return "CX_CXXInvalidAccessSpecifier";
				case CX_CXXPublic: return "CX_CXXPublic";
				case CX_CXXProtected: return "CX_CXXProtected";
				case CX_CXXPrivate: return "CX_CXXPrivate";
				}}())
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}
		case CXCursor_ParmDecl: {
			CXType paramtype = clang_getCursorType(c);
			std::string paramname = clang_getCString(clang_getCursorSpelling(c));
			ISOUT(name, paramname);
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(paramtype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(paramtype))))
			INOUT(has default, has_default_argument(c))
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}
		case CXCursor_TypedefDecl:
		case CXCursor_TypeAliasDecl: {
			CXType aliastype = clang_getCursorType(c);
			std::string canonicalname = clang_getCString(clang_getCursorSpelling(c));
			ISOUT(Canonical name, canonicalname);
			std::string fullname = next_data.parentname + std::string("::") + canonicalname;
			ISOUT(full name, fullname)
			ISOUT(typename, clang_getCString(clang_getTypeSpelling(aliastype)))
			ISOUT(canonical typename, clang_getCString(
				clang_getTypeSpelling(clang_getCanonicalType(aliastype))))
			INOUT(sizeof, clang_Type_getSizeOf(aliastype))
			INOUT(CXXAccessSpecifier, clang_getCXXAccessSpecifier(c))
			visit_annotations(c, next_data);
			recurse = false;
			break;
		}
		case CXCursor_FriendDecl:
			INOUT(skipped, "friend skipped");
			return CXChildVisit_Continue;
		case CXCursor_UnexposedDecl:
			INOUT(skipped, "unexposed skipped");
			return CXChildVisit_Continue;
		case CXCursor_LinkageSpec:
			break;
		default:
			std::cout << "\033[1A\033[1G\033[100Cdefault\n";
			recurse = false;
			break;
	}

	if (recurse)
		clang_visitChildren(c, visitor, &next_data);
	return CXChildVisit_Continue;
}
} // namespace thpg::cppmake::parse
#undef INOUT
#undef ISOUT
#undef IOUT
#undef COUTLEFT

