// json-framework, branch 2.2 (SBJson; the assertion in the parser names it), rebuilt from the program:
// the library's source was not at hand.
#import <Foundation/Foundation.h>

extern NSString *SBJSONErrorDomain;

enum {
    EUNSUPPORTED = 1, EPARSENUM, EPARSE, EFRAGMENT, ECTRL, EUNICODE, EDEPTH, EESCAPE, ETRAILCOMMA, ETRAILGARBAGE,
    EEOF, EINPUT
};

@interface SBJsonBase : NSObject {
    NSMutableArray *errorTrace;
@protected
    NSUInteger depth, maxDepth;
}
@property NSUInteger maxDepth;
@property(copy, readonly) NSArray *errorTrace;
- (void)addErrorWithCode:(NSUInteger)code description:(NSString *)str;
- (void)clearErrorTrace;
@end

@interface SBJsonParser : SBJsonBase {
@private
    const char *c;
}
- (id)objectWithString:(NSString *)repr;
@end

@interface SBJsonParser (Private)
- (id)fragmentWithString:(id)repr;
- (BOOL)scanValue:(NSObject **)o;
- (BOOL)scanRestOfArray:(NSMutableArray **)o;
- (BOOL)scanRestOfDictionary:(NSMutableDictionary **)o;
- (BOOL)scanRestOfNull:(NSNull **)o;
- (BOOL)scanRestOfFalse:(NSNumber **)o;
- (BOOL)scanRestOfTrue:(NSNumber **)o;
- (BOOL)scanRestOfString:(NSMutableString **)o;
- (BOOL)scanNumber:(NSNumber **)o;
- (BOOL)scanHexQuad:(unichar *)x;
- (BOOL)scanUnicodeChar:(unichar *)x;
- (BOOL)scanIsAtEnd;
@end

@interface SBJsonWriter : SBJsonBase {
@private
    BOOL sortKeys, humanReadable;
}
@property BOOL humanReadable;
@property BOOL sortKeys;
- (NSString *)stringWithObject:(id)value;
@end

@interface SBJsonWriter (Private)
- (NSString *)stringWithFragment:(id)value;
- (BOOL)appendValue:(id)fragment into:(NSMutableString *)json;
- (BOOL)appendArray:(NSArray *)fragment into:(NSMutableString *)json;
- (BOOL)appendDictionary:(NSDictionary *)fragment into:(NSMutableString *)json;
- (BOOL)appendString:(NSString *)fragment into:(NSMutableString *)json;
- (NSString *)indent;
@end

@interface SBJSON : SBJsonBase {
@private
    SBJsonParser *jsonParser;
    SBJsonWriter *jsonWriter;
}
@property BOOL humanReadable;
@property BOOL sortKeys;
- (id)fragmentWithString:(NSString *)repr;
- (id)objectWithString:(NSString *)repr;
- (NSString *)stringWithObject:(id)value;
- (NSString *)stringWithFragment:(id)value;
- (id)fragmentWithString:(NSString *)jsonText error:(NSError **)error;
- (id)objectWithString:(NSString *)jsonText error:(NSError **)error;
- (id)objectWithString:(id)value allowScalar:(BOOL)x error:(NSError **)error;
- (NSString *)stringWithObject:(id)value error:(NSError **)error;
- (NSString *)stringWithFragment:(id)value error:(NSError **)error;
- (NSString *)stringWithObject:(id)value allowScalar:(BOOL)x error:(NSError **)error;
@end
