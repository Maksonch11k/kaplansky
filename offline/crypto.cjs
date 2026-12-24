'use strict'
// Synchronous, streaming SHA-256 for the offline application's UTF-8 strings.
// No host modules or DOM. Each hash holds one block and its own word schedule.
const K=Int32Array.of(
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
)
function r(x,n) {return (x>>>n)|(x<<(32-n))}
class SHA256 {
  constructor() {
    this.h=Int32Array.of(0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                         0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19)
    this.w=new Int32Array(64)
    this.used=0
    this.low=0
    this.high=0
    this.done=false
  }
  block() {
    const s=this.h,w=this.w
    let a=s[0],b=s[1],c=s[2],d=s[3],e=s[4],f=s[5],g=s[6],h=s[7]
    for(let i=16;i<64;i++) {
      const x=w[i-15],y=w[i-2]
      w[i]=w[i-16]+(r(x,7)^r(x,18)^(x>>>3))+w[i-7]+(r(y,17)^r(y,19)^(y>>>10))
    }
    for(let i=0;i<64;i++) {
      const t=h+(r(e,6)^r(e,11)^r(e,25))+((e&f)^(~e&g))+K[i]+w[i]
      const u=(r(a,2)^r(a,13)^r(a,22))+((a&b)^(a&c)^(b&c))
      h=g;g=f;f=e;e=(d+t)|0
      d=c;c=b;b=a;a=(t+u)|0
    }
    s[0]+=a;s[1]+=b;s[2]+=c;s[3]+=d
    s[4]+=e;s[5]+=f;s[6]+=g;s[7]+=h
    this.used=0
  }
  byte(x) {
    // All four bytes are shifted in before a word can be read by block().
    const i=this.used++>>>2
    this.w[i]=(this.w[i]<<8)|x
    if(this.used===64)this.block()
  }
  update(text,encoding='utf8') {
    if(this.done)throw Error('Digest already called')
    if(typeof text!=='string'||(encoding!=='utf8'&&encoding!=='utf-8'))throw TypeError('Expected UTF-8 string')
    let length=text.length
    for(let i=0;i<text.length;i++) {
      let x=text.charCodeAt(i)
      if(x<128) {
        this.byte(x)
        continue
      }
      if(x<2048) {
        this.byte(192|(x>>>6))
        length++
      } else {
        // Like Node, encode each update independently. An unpaired surrogate
        // becomes U+FFFD even when the next update starts with its counterpart.
        if(x>=0xd800 && x<=0xdfff) {
          x=text.codePointAt(i)
          if(x<65536)x=0xfffd
          else i++
        }
        if(x<65536)this.byte(224|(x>>>12))
        else {
          this.byte(240|(x>>>18))
          this.byte(128|((x>>>12)&63))
        }
        this.byte(128|((x>>>6)&63))
        length+=2
      }
      this.byte(128|(x&63))
    }
    const total=this.low+length
    this.low=total>>>0
    this.high=(this.high+Math.floor(total/4294967296))>>>0
    return this
  }
  digest(encoding) {
    if(this.done)throw Error('Digest already called')
    if(encoding!=='hex')throw TypeError('Expected hex output')
    this.done=true
    this.byte(128)
    while(this.used!==56)this.byte(0)
    this.w[14]=(this.high<<3)|(this.low>>>29)
    this.w[15]=this.low<<3
    this.block()
    let hex=''
    for(let i=0;i<8;i++)hex+=(this.h[i]>>>0).toString(16).padStart(8,'0')
    return hex
  }
}
function createHash(algorithm) {
  if(algorithm!=='sha256')throw Error('Expected sha256')
  return new SHA256()
}
function randomUUID() {return globalThis.crypto.randomUUID()}
module.exports={createHash,randomUUID}
