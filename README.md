# genrelease

A tiny tool which creates a fake release consisting of sparse files and an SFV record. Suitable for speedtests and alike. Creating sparse files ensures that no disk space is consumed on target. Suitable for network bandwith measurement and other optimizations. 

It can also be a helper for troubleshooting and testing other project items such as zipscripts or alike. A new name is generated each run with randomization in the filenames to avoid dupe rejections. 

If successful the program returns exit code 0 with the release directory in stdout, otherwise it will return a non-zero exit code.

## Build

You'll need a C compiler and **zlib-ng** (with its headers). 
See [zlib-ng/zlib-ng](https://github.com/zlib-ng/zlib-ng)

```sh
make
```

Cleanup:

```sh
make clean
```

## Usage

```sh
./genrelease -f <files> -s <size_in_MB>
```

- `-f` — number of files
- `-s` — size per record in MB

### Example

```sh
$ ./genrelease -f 20 -s 500
Please.Nuke.Me.S52E32.20x500M-Sattie
$ echo $?
0
```

Generated structure:

```
Please.Nuke.Me.S52E32.20x500M-Sattie/
  please.nuke.me.ab02cd45.s52e32.20x500m-sattie.rar
  please.nuke.me.ab02cd45.s52e32.20x500m-sattie.r00
  please.nuke.me.ab02cd45.s52e32.20x500m-sattie.r01
  ...
  please.nuke.me.ab02cd45.s52e32.20x500m-sattie.r18
  please.nuke.me.ab02cd45.s52e32.20x500m-sattie.sfv
```

## References

- [zlib-ng](https://github.com/zlib-ng/zlib-ng) — the CRC32 implementation used for the SFV checksums.
</content>
</invoke>
