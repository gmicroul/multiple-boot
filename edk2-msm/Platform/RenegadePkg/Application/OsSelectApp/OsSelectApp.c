#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiApplicationEntryPoint.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/PartitionInfo.h>

#define OS_SELECT_MAX_IMAGE_SIZE (64 * 1024 * 1024)

STATIC EFI_STATUS
FindPartition(
  IN CHAR16 *Name,
  OUT EFI_HANDLE *Handle,
  OUT EFI_BLOCK_IO_PROTOCOL **BlockIo
  )
{
  EFI_STATUS Status;
  EFI_HANDLE *Handles = NULL;
  UINTN Count = 0;
  UINTN Index;

  Status = gBS->LocateHandleBuffer(
    ByProtocol,
    &gEfiPartitionInfoProtocolGuid,
    NULL,
    &Count,
    &Handles
    );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  for (Index = 0; Index < Count; Index++) {
    EFI_PARTITION_INFO_PROTOCOL *PartitionInfo = NULL;
    EFI_BLOCK_IO_PROTOCOL *Block = NULL;

    Status = gBS->HandleProtocol(
      Handles[Index],
      &gEfiPartitionInfoProtocolGuid,
      (VOID **)&PartitionInfo
      );
    if (EFI_ERROR(Status) || PartitionInfo == NULL ||
        PartitionInfo->Type != PARTITION_TYPE_GPT ||
        StrCmp(PartitionInfo->Info.Gpt.PartitionName, Name) != 0) {
      continue;
    }

    Status = gBS->HandleProtocol(
      Handles[Index],
      &gEfiBlockIoProtocolGuid,
      (VOID **)&Block
      );
    if (!EFI_ERROR(Status) && Block != NULL) {
      *Handle = Handles[Index];
      *BlockIo = Block;
      gBS->FreePool(Handles);
      return EFI_SUCCESS;
    }
  }

  gBS->FreePool(Handles);
  return EFI_NOT_FOUND;
}

STATIC UINT64
AlignUp(UINT64 Value, UINT32 Alignment)
{
  return (Value + Alignment - 1) & ~((UINT64)Alignment - 1);
}

STATIC EFI_STATUS
ReadAndroidImageSize(
  IN EFI_BLOCK_IO_PROTOCOL *BlockIo,
  OUT UINT64 *ImageSize
  )
{
  EFI_STATUS Status;
  UINT32 BlockSize = BlockIo->Media->BlockSize;
  UINT8 *Header;
  UINT32 KernelSize;
  UINT32 RamdiskSize;
  UINT32 SecondSize;
  UINT32 PageSize;

  if (BlockSize < 512 || (BlockSize & (BlockSize - 1)) != 0) {
    return EFI_UNSUPPORTED;
  }

  Header = AllocateZeroPool(BlockSize);
  if (Header == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = BlockIo->ReadBlocks(
    BlockIo,
    BlockIo->Media->MediaId,
    0,
    BlockSize,
    Header
    );
  if (EFI_ERROR(Status)) {
    FreePool(Header);
    return Status;
  }

  if (CompareMem(Header, "ANDROID!", 8) != 0) {
    FreePool(Header);
    return EFI_UNSUPPORTED;
  }

  KernelSize = *(UINT32 *)(Header + 8);
  RamdiskSize = *(UINT32 *)(Header + 16);
  SecondSize = *(UINT32 *)(Header + 24);
  PageSize = *(UINT32 *)(Header + 36);
  FreePool(Header);

  if (PageSize < 2048 || (PageSize & (PageSize - 1)) != 0) {
    return EFI_UNSUPPORTED;
  }

  *ImageSize = PageSize +
    AlignUp(KernelSize, PageSize) +
    AlignUp(RamdiskSize, PageSize) +
    AlignUp(SecondSize, PageSize);
  if (*ImageSize > OS_SELECT_MAX_IMAGE_SIZE) {
    return EFI_UNSUPPORTED;
  }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS
CopyBootImage(IN CHAR16 *SourceName)
{
  EFI_STATUS Status;
  EFI_HANDLE SourceHandle = NULL;
  EFI_HANDLE BootHandle = NULL;
  EFI_BLOCK_IO_PROTOCOL *Source = NULL;
  EFI_BLOCK_IO_PROTOCOL *Boot = NULL;
  UINT64 ImageSize = 0;
  UINT64 Capacity;
  VOID *Buffer = NULL;

  Status = FindPartition(SourceName, &SourceHandle, &Source);
  if (EFI_ERROR(Status)) {
    Print(L"Cannot find boot image partition: %s (%r)\n", SourceName, Status);
    return Status;
  }
  Status = FindPartition(L"boot", &BootHandle, &Boot);
  if (EFI_ERROR(Status)) {
    Print(L"Cannot find destination boot partition (%r)\n", Status);
    return Status;
  }

  Status = ReadAndroidImageSize(Source, &ImageSize);
  if (EFI_ERROR(Status)) {
    Print(L"Invalid Android boot image in %s (%r)\n", SourceName, Status);
    return Status;
  }

  Capacity = (UINT64)Source->Media->BlockSize * (Source->Media->LastBlock + 1);
  if (ImageSize > Capacity ||
      ImageSize > (UINT64)Boot->Media->BlockSize * (Boot->Media->LastBlock + 1)) {
    return EFI_UNSUPPORTED;
  }

  Buffer = AllocateZeroPool((UINTN)ImageSize);
  if (Buffer == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = Source->ReadBlocks(
    Source,
    Source->Media->MediaId,
    0,
    (UINTN)ImageSize,
    Buffer
    );
  if (!EFI_ERROR(Status)) {
    Status = Boot->WriteBlocks(
      Boot,
      Boot->Media->MediaId,
      0,
      (UINTN)ImageSize,
      Buffer
      );
  }
  if (!EFI_ERROR(Status)) {
    Status = Boot->FlushBlocks(Boot);
  }

  FreePool(Buffer);
  if (!EFI_ERROR(Status)) {
    Print(L"Installed %s as the next boot image.\n", SourceName);
  }
  return Status;
}

EFI_STATUS
EFIAPI
OsSelectAppEntryPoint(
  IN EFI_HANDLE ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS Status;
  EFI_LOADED_IMAGE_PROTOCOL *LoadedImage = NULL;
  CHAR16 *SourceName = L"sailfish-boot";

  Status = gBS->HandleProtocol(
    ImageHandle,
    &gEfiLoadedImageProtocolGuid,
    (VOID **)&LoadedImage
    );
  if (!EFI_ERROR(Status) && LoadedImage != NULL &&
      LoadedImage->LoadOptions != NULL &&
      LoadedImage->LoadOptionsSize >= sizeof(CHAR16) * 2) {
    CHAR16 *Options = (CHAR16 *)LoadedImage->LoadOptions;
    while (*Options == L' ') {
      Options++;
    }
    if (*Options != L'\0') {
      SourceName = Options;
    }
  }

  Status = CopyBootImage(SourceName);
  if (EFI_ERROR(Status)) {
    Print(L"OS selection failed: %r\n", Status);
    gBS->Stall(5 * 1000 * 1000);
    return Status;
  }

  gRT->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);
  return EFI_SUCCESS;
}
